param(
    [Parameter(Mandatory)]
    [ValidateRange(1, [int]::MaxValue)]
    [int]$InterfaceIndex
)

$ErrorActionPreference = 'Stop'
$socket = $null
$stream = $null
$tls = $null
$reader = $null
$wait = $null
$result = [ordered]@{ ipv4 = $false; gateway = $false; interfaceHttps = $false }
try {
    if (!(Get-NetIPInterface -InterfaceIndex $InterfaceIndex -AddressFamily IPv4 -ErrorAction SilentlyContinue)) {
        $result['probeError'] = 'InterfaceUnavailable'
        [pscustomobject]$result
        return
    }
    $config = Get-NetIPConfiguration -InterfaceIndex $InterfaceIndex
    $address = $config.IPv4Address | Where-Object {
        $_.AddressState -eq 'Preferred' -and $_.IPAddress -notlike '169.254.*'
    } | Select-Object -First 1
    $result.ipv4 = [bool]$address
    $result.gateway = [bool]$config.IPv4DefaultGateway
    if (!$result.ipv4 -or !$result.gateway) {
        [pscustomobject]$result
        return
    }

    $source = [System.Net.IPAddress]::Parse($address.IPAddress)
    $dest = [System.Net.IPAddress]::Parse('8.8.8.8')
    $socket = [System.Net.Sockets.Socket]::new('InterNetwork', 'Stream', 'Tcp')
    $socket.SendTimeout = 8000
    $socket.ReceiveTimeout = 8000
    # Windows IP_UNICAST_IF, with the interface index in network byte order.
    $unicastInterface = [System.Net.Sockets.SocketOptionName]31
    $socket.SetSocketOption('IP', $unicastInterface, [System.Net.IPAddress]::HostToNetworkOrder($InterfaceIndex))
    $socket.Bind([System.Net.IPEndPoint]::new($source, 0))
    $connect = $socket.BeginConnect($dest, 443, $null, $null)
    $wait = $connect.AsyncWaitHandle
    if (!$wait.WaitOne(8000)) { throw [TimeoutException]::new() }
    $socket.EndConnect($connect)

    $stream = [System.Net.Sockets.NetworkStream]::new($socket)
    $tls = [System.Net.Security.SslStream]::new($stream)
    $tls.AuthenticateAsClient('dns.google')
    $request = [Text.Encoding]::ASCII.GetBytes("GET /resolve?name=example.com&type=A HTTP/1.0`r`nHost: dns.google`r`nConnection: close`r`n`r`n")
    $tls.Write($request, 0, $request.Length)
    $reader = [IO.StreamReader]::new($tls, [Text.Encoding]::ASCII)
    $data = [char[]]::new(16384)
    $length = $reader.ReadBlock($data, 0, $data.Length)
    if ($length -gt 0 -and $length -lt $data.Length) {
        $response = (-join $data[0..($length - 1)]) -split "`r`n`r`n", 2
        if ($response.Count -eq 2 -and $response[0] -match '^HTTP/1\.[01] 200\b') {
            $answer = ConvertFrom-Json -InputObject $response[1]
            $result.interfaceHttps = $answer.Status -eq 0 -and
                @($answer.Answer | Where-Object type -eq 1).Count -gt 0
        }
    }
} catch {
    $result['probeError'] = $_.Exception.GetBaseException().GetType().Name
} finally {
    if ($reader) { $reader.Dispose() }
    if ($tls) { $tls.Dispose() }
    if ($stream) { $stream.Dispose() }
    if ($socket) { $socket.Dispose() }
    if ($wait) { $wait.Dispose() }
}

[pscustomobject]$result
