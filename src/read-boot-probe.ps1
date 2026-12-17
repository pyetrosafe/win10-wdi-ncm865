param(
    [int]$WaitSeconds = 0,
    [byte[]]$RawDump
)

# Reads the scripted boot probe result straight from the device registry.
# The registry key is readable by a standard user, so no elevation is
# required: after a reboot the driver writes the dump on its own.

$ErrorActionPreference = 'Continue'

function Get-NcmKey {
    $dev = Get-PnpDevice -PresentOnly |
        Where-Object InstanceId -like 'PCI\VEN_17CB&DEV_1107&SUBSYS_E0F7105B*' |
        Select-Object -First 1
    if (-not $dev) { return $null }
    $path = "HKLM:\SYSTEM\CurrentControlSet\Enum\$($dev.InstanceId)\Device Parameters"
    if (-not (Test-Path -LiteralPath $path)) { return $null }
    return [pscustomobject]@{ Device = $dev; Path = $path }
}

$bar0Offsets = @(0x00,0x04,0x08,0x0c,0x10,0x14,0x18,0x1c,
                  0x20,0x24,0x28,0x2c,0x30,0x34,0x38,0x3c,
                  0x40,0x44,0x48,0x4c,0x50,0x54,0x58,0x5c)
$bhiOffsets  = @(0x00,0x04,0x08,0x0c,0x10,0x14,0x18,0x20,
                  0x24,0x28,0x2c,0x30,0x34,0x38,0x3c)
# BHIe shares the BHI base: the BHIe window is at BHI+0x124.
$bhieOffsets = @(0x124,
                  0x150,0x154,0x158,0x15c,0x160,0x164,0x168,0x16c,
                  0x170,0x174,0x178,0x17c,
                  0x184,0x188,0x18c,0x190,0x194,0x198,0x19c)

$phaseNames = @('Boot1','Boot1State2','Boot1State1','Unused1',
                  'Boot2','Boot2State1','Boot2State2','Unused2')
$attemptFields = @('Status','Ownership','BhiStatusBefore','BhiStatusAfter',
                    'DoorbellBefore','DoorbellAfter','ExecEnvBefore','ExecEnvAfter',
                    'CtrlBefore','CtrlAfter','MhiStatusBefore','MhiStatusAfter',
                    'AddressLow','AddressHigh','Extra','SizeReadback',
                    'MhiState','ReadyWait','PollLast','PollCount',
                    'VectorEntry0Addr','VectorEntry0Length','ImageWord','Flags',
                    'TxVecStatus','TxVecDb','SeqMatch','ExecEnvEnd',
                    'MhiStatusEnd','CtrlEnd','RxVecStatus','BhieSocId')

$finalFields = @('Status','ResetStatus','BuffersReleased','BhiOffset','BhieOffset',
                 'WindowConsistency','MhiCtrl','MhiStatus','ExecEnv','MhiResetWait',
                 'Profile','Scenarios','SblOk','BhieOk','VectorLow','VectorHigh',
                 'VectorBytes','InitMhiCtrl','InitMhiStatus','InitExecEnv',
                 'InitBhiStatus','BhieVectorLow','BhieVectorSize','BhieStatus')

$bar0Count = 24
$bhiCount = 15
$bhieCount = 20
$mhiCoreCount = 16
$scenarioCount = 8
$scenarioWords = 32
$finalCount = 24
$totalWords = $bar0Count + $bhiCount + $bhieCount + $mhiCoreCount + ($scenarioCount * $scenarioWords) + $finalCount
$totalBytes = $totalWords * 4
$mhiFields = @('Status','Flags','Version','ConfigBefore','ConfigAfter',
               'ChanDbOffset','EventDbOffset','RegLength',
               'CcAbapLow','CcAbapHigh','CrCbapLow','CrCbapHigh','EcAbapLow','EcAbapHigh',
               'CtrlBaseLow','CtrlBaseHigh','CtrlLimitLow','CtrlLimitHigh',
               'DataBaseLow','DataBaseHigh','DataLimitLow','DataLimitHigh',
               'CtrlBefore','CtrlAfter','StatusBefore','StatusAfter',
               'ExecEnvBefore','ExecEnvAfter','StateAfter','PollCount','WaitMs','DbLow','DbHigh')
$commandFields = @('Status','Flags','DoorbellLow','DoorbellHigh','EventsSeen',
                   'EventPointerLow','EventPointerHigh','EventDword0','EventDword1','MhiStatus')
$ipcrFields = @('Status','TxStartStatus','TxStartCode','RxStartStatus','RxStartCode',
                'TxEvents','RxFrames','RxFirstBytes','RxFirstWord','HelloReceived',
                'WlfwFound','WlfwInstance','WlfwNode','WlfwPort','MhiStatus',
                'EventsSeen','LastDword0','LastDword1','TxRingProgress','RxRingProgress',
                'TxState','RxState','TxStartRpLow','TxStartRpHigh','RxStartRpLow','RxStartRpHigh',
                'TxFinalRpLow','TxFinalRpHigh','RxFinalRpLow','RxFinalRpHigh',
                'TxBeforeRpLow','TxBeforeRpHigh','RxBeforeRpLow','RxBeforeRpHigh',
                'DataEventRpLow','DataEventRpHigh','UnreportedEvents',
                'QmiSent','QmiReceived','QmiResult','QmiError',
                'MemSegments','MemFirstSize','MemFirstType','MemSecondSize','MemSecondType','MemTotal',
                'MemAllocStatus','MemReady','TargetBoardId','TargetChipId','TargetSocId',
                'MemAddr0Low','MemAddr0High','MemAddr1Low','MemAddr1High',
                'MemPrepareStatus','MemFreeStatus',
                'CommonPhysicalLow','CommonPhysicalHigh','CommonAddressMatch',
                'QmiStep','QmiMax','BdfChunks','BdfType','BdfFileId','BdfBytes',
                'BdfTlvBytes','M3Status','M3AddressLow','M3AddressHigh','M3Size',
                'FileStatus','FwReady',
                'WlanStage','WlanIniResult','WlanIniError','WlanCfgResult','WlanCfgError',
                'WlanCfgBytes','WlanModeResult','WlanModeError','WlanModeValue',
                'QmiTraceCount','QmiTraceBase')

# The trace follows the IPCR evidence. Every entry names the handshake step
# of a request, the message id, the result and the error code.
$traceEntryWords = 4
$traceEntries = 64

# Layout of the Ncm865RddmResult value: status, environment, mhi status, rx
# status, token, bhi error, header length, the captured header, the Q6 SRAM
# window length, that window, the trace length and the trace window.
$rddmFields = @('Status','Environment','MhiStatus','RxStatus','Token','BhiError','HeaderBytes')

# Layout of the Ncm865QmiWireResult value: the lengths and checksums of the
# captured REQUEST_MEM and RESPOND_MEM payloads, then the captured frames.
$wireFields = @('RequestBytes','RequestChecksum','ReplyBytes','ReplyChecksum')

function Convert-Dump {
    param([byte[]]$Bytes)
    $mhiBytes = $totalBytes + 4 * $mhiFields.Count
    $commandBytes = $mhiBytes + 4 * $commandFields.Count
    $ipcrBytes = $commandBytes + 4 * $ipcrFields.Count
    $firstIpcrBytes = $commandBytes + 4 * 15
    $extendedIpcrBytes = $commandBytes + 4 * 22
    $ipcrRpBytes = $commandBytes + 4 * 30
    $ipcrBeforeRpBytes = $commandBytes + 4 * 34
    $ipcrRestoredRpBytes = $commandBytes + 4 * 35
    $ipcrEventRpBytes = $commandBytes + 4 * 37
    $ipcrQmiBytes = $commandBytes + 4 * 41
    $ipcrMemRequestBytes = $commandBytes + 4 * 47
    $ipcrOldFullBytes = $commandBytes + 4 * 52
    $ipcrFullBytes = $commandBytes + 4 * $ipcrFields.Count
    $traceBytes = $ipcrFullBytes + 4 * $traceEntryWords * $traceEntries
    if (-not $Bytes -or $Bytes.Length -notin @($totalBytes, $mhiBytes, $commandBytes, $firstIpcrBytes, $extendedIpcrBytes, $ipcrRpBytes, $ipcrBeforeRpBytes, $ipcrRestoredRpBytes, $ipcrEventRpBytes, $ipcrQmiBytes, $ipcrMemRequestBytes, $ipcrOldFullBytes, $ipcrFullBytes, $traceBytes)) {
        return $null
    }
    $hasMhi = $Bytes.Length -gt $totalBytes
    $u = @()
    for ($i = 0; $i + 4 -le $Bytes.Length; $i += 4) { $u += [BitConverter]::ToUInt32($Bytes, $i) }

    $bar0 = [ordered]@{}
    for ($i = 0; $i -lt $bar0Count; $i++) { $bar0[('0x{0:X2}' -f $bar0Offsets[$i])] = ('0x{0:X8}' -f $u[$i]) }
    $bhi = [ordered]@{}
    for ($i = 0; $i -lt $bhiCount; $i++) { $bhi[('0x{0:X2}' -f $bhiOffsets[$i])] = ('0x{0:X8}' -f $u[$bar0Count + $i]) }
    $bhie = [ordered]@{}
    for ($i = 0; $i -lt $bhieCount; $i++) { $bhie[('0x{0:X2}' -f $bhieOffsets[$i])] = ('0x{0:X8}' -f $u[$bar0Count + $bhiCount + $i]) }

    $mhiCore = [ordered]@{}
    $coreStart = if ($hasMhi) { 0 } else { 0x1000 }
    for ($i = 0; $i -lt $mhiCoreCount; $i++) {
        $mhiCore[('0x{0:X4}' -f ($coreStart + $i * 4))] = ('0x{0:X8}' -f $u[$bar0Count + $bhiCount + $bhieCount + $i])
    }

    $base = $bar0Count + $bhiCount + $bhieCount + $mhiCoreCount
    $attempts = [ordered]@{}
    $phaseCount = if ($hasMhi) { 1 } else { $scenarioCount }
    for ($a = 0; $a -lt $phaseCount; $a++) {
        $entry = [ordered]@{}
        for ($f = 0; $f -lt $scenarioWords; $f++) {
            $entry[$attemptFields[$f]] = ('0x{0:X8}' -f $u[$base + ($a * $scenarioWords) + $f])
        }
        $attempts[$phaseNames[$a]] = $entry
    }

    $final = [ordered]@{}
    $fbase = $base + ($scenarioCount * $scenarioWords)
    for ($f = 0; $f -lt $finalCount; $f++) {
        $final[$finalFields[$f]] = ('0x{0:X8}' -f $u[$fbase + $f])
    }

    $mhi = $null
    if ($hasMhi) {
        $mhi = [ordered]@{}
        for ($i = 0; $i -lt $mhiFields.Count; $i++) {
            $mhi[$mhiFields[$i]] = '0x{0:X8}' -f $u[$totalWords + $i]
        }
    }
    $command = $null
    if ($Bytes.Length -ge $commandBytes) {
        $command = [ordered]@{}
        $start = $totalWords + $mhiFields.Count
        for ($i = 0; $i -lt $commandFields.Count; $i++) {
            $command[$commandFields[$i]] = '0x{0:X8}' -f $u[$start + $i]
        }
    }
    $ipcr = $null
    if ($Bytes.Length -ge $firstIpcrBytes) {
        $ipcr = [ordered]@{}
        $start = $totalWords + $mhiFields.Count + $commandFields.Count
        $limit = [Math]::Min($ipcrFields.Count, $u.Count - $start)
        for ($i = 0; $i -lt $limit; $i++) {
            $name = if ($Bytes.Length -eq $ipcrRestoredRpBytes -and $i -eq 34) {
                'RestoredCursors'
            } else {
                $ipcrFields[$i]
            }
            $ipcr[$name] = '0x{0:X8}' -f $u[$start + $i]
        }
    }
    # The trace lists every request that was answered.
    $trace = $null
    $traceStart = $totalWords + $mhiFields.Count + $commandFields.Count + $ipcrFields.Count
    if ($u.Count -gt $traceStart) {
        $trace = [ordered]@{}
        $available = [Math]::Floor(($u.Count - $traceStart) / $traceEntryWords)
        $count = [Math]::Min($traceEntries, $available)
        for ($e = 0; $e -lt $count; $e++) {
            $base = $traceStart + $e * $traceEntryWords
            $msg = $u[$base + 1]
            if ($msg -eq 0 -and $u[$base] -eq 0) { continue }
            $trace[('Exchange' + $e)] = ('step={0} msg=0x{1:X4} result={2} error={3}' -f
                $u[$base], $msg, $u[$base + 2], $u[$base + 3])
        }
    }
    return [pscustomobject]@{ Bar0 = $bar0; Bhi = $bhi; Bhie = $bhie; MhiCore = $mhiCore; Attempts = $attempts; Final = $final; Mhi = $mhi; Command = $command; Ipcr = $ipcr; Trace = $trace }
}

function Convert-Rddm {
    param([byte[]]$Bytes)
    if (-not $Bytes -or $Bytes.Length -lt 28) { return $null }
    $u = @()
    for ($i = 0; $i + 4 -le 28; $i += 4) { $u += [BitConverter]::ToUInt32($Bytes, $i) }
    $out = [ordered]@{}
    for ($i = 0; $i -lt $rddmFields.Count; $i++) { $out[$rddmFields[$i]] = '0x{0:X8}' -f $u[$i] }
    $take = [Math]::Min([int]$u[6], 64)
    $out['Header'] = if ($take -gt 0) {
        (0..($take - 1) | ForEach-Object { '{0:X2}' -f $Bytes[28 + $_] }) -join ' '
    } else { '' }
    $q6Bytes = 0
    $traceBytes = 0
    if ($Bytes.Length -ge 28 + 8192 + 4) {
        $q6Bytes = [BitConverter]::ToUInt32($Bytes, 28 + 8192)
        $out['Q6Bytes'] = '0x{0:X8}' -f $q6Bytes
    }
    if ($Bytes.Length -ge 28 + 8192 + 4 + 0x10000 + 4) {
        $traceBytes = [BitConverter]::ToUInt32($Bytes, 28 + 8192 + 4 + 0x10000)
        $out['TraceBytes'] = '0x{0:X8}' -f $traceBytes
    }
    $out['TotalBytes'] = $Bytes.Length
    return [pscustomobject]$out
}

function Convert-Wire {
    param([byte[]]$Bytes)
    if (-not $Bytes -or $Bytes.Length -lt 16) { return $null }
    $u = @()
    for ($i = 0; $i + 4 -le 16; $i += 4) { $u += [BitConverter]::ToUInt32($Bytes, $i) }
    $out = [ordered]@{}
    for ($i = 0; $i -lt 4; $i++) { $out[$wireFields[$i]] = '0x{0:X8}' -f $u[$i] }
    $requestLength = [Math]::Min([int]$u[0], 128)
    $replyLength = [Math]::Min([int]$u[2], 128)
    $out['Request'] = if ($requestLength -gt 0) {
        (0..($requestLength - 1) | ForEach-Object { '{0:X2}' -f $Bytes[16 + $_] }) -join ' '
    } else { '' }
    $out['Reply'] = if ($replyLength -gt 0) {
        (0..($replyLength - 1) | ForEach-Object { '{0:X2}' -f $Bytes[144 + $_] }) -join ' '
    } else { '' }
    if ($Bytes.Length -ge 16 + 256 + 4) {
        $frameCount = [BitConverter]::ToUInt32($Bytes, 16 + 256)
        $out['FrameCount'] = '0x{0:X8}' -f $frameCount
        for ($slot = 0; $slot -lt 4; $slot++) {
            $lengthOffset = 16 + 256 + 4 + $slot * 4
            $dataOffset = 16 + 256 + 4 + 16 + $slot * 256
            if ($Bytes.Length -lt $dataOffset + 256) { break }
            $length = [BitConverter]::ToUInt32($Bytes, $lengthOffset)
            $length = [Math]::Min([int]$length, 256)
            $out[('Frame' + $slot)] = if ($length -gt 0) {
                (0..($length - 1) | ForEach-Object { '{0:X2}' -f $Bytes[$dataOffset + $_] }) -join ' '
            } else { '' }
        }
    }
    if ($Bytes.Length -ge 1324 + 256) {
        # The head of the last board-data request follows the captured
        # frames: its size, its checksum and the first 256 bytes.
        $bdfLength = [BitConverter]::ToUInt32($Bytes, 1316)
        $out['BdfBytes'] = '0x{0:X8}' -f $bdfLength
        $out['BdfChecksum'] = '0x{0:X8}' -f [BitConverter]::ToUInt32($Bytes, 1320)
        $take = [Math]::Min([int]$bdfLength, 256)
        $out['Bdf'] = if ($take -gt 0) {
            (0..($take - 1) | ForEach-Object { '{0:X2}' -f $Bytes[1324 + $_] }) -join ' '
        } else { '' }
    }
    if ($Bytes.Length -ge 1588 + 512) {
        # The WLAN configuration request follows the board data: its size,
        # its checksum and the first 512 bytes.
        $cfgLength = [BitConverter]::ToUInt32($Bytes, 1580)
        $out['WlanCfgBytes'] = '0x{0:X8}' -f $cfgLength
        $out['WlanCfgChecksum'] = '0x{0:X8}' -f [BitConverter]::ToUInt32($Bytes, 1584)
        $take = [Math]::Min([int]$cfgLength, 512)
        $out['WlanCfg'] = if ($take -gt 0) {
            (0..($take - 1) | ForEach-Object { '{0:X2}' -f $Bytes[1588 + $_] }) -join ' '
        } else { '' }
    }
    return [pscustomobject]$out
}

function Get-StatusText {
    param([string]$Hex)
    $value = [Convert]::ToUInt32($Hex.Substring(2), 16)
    if ($value -eq 0xC00000B5) { return "$Hex (STATUS_IO_TIMEOUT)" }
    if ($value -eq 0xC0000001) { return "$Hex (STATUS_UNSUCCESSFUL)" }
    if ($value -eq 0xC00000BB) { return "$Hex (STATUS_NOT_SUPPORTED)" }
    if ($value -eq 0xC000000D) { return "$Hex (STATUS_INVALID_PARAMETER)" }
    if ($value -eq 0xC0000002) { return "$Hex (STATUS_NOT_IMPLEMENTED)" }
    if ($value -eq 0xC0000043) { return "$Hex (STATUS_DEVICE_NOT_CONNECTED)" }
    if ($value -eq 0xC00000C4) { return "$Hex (STATUS_DEVICE_REMOVED)" }
    if ($value -eq 0xC00000BA) { return "$Hex (STATUS_IO_DEVICE_ERROR)" }
    return $Hex
}

function Get-FlagText {
    param([string]$Hex)
    $value = [Convert]::ToUInt32($Hex.Substring(2), 16)
    $names = @()
    if ($value -band 1) { $names += 'Sbl' }
    if ($value -band 2) { $names += 'Bhie' }
    if ($value -band 4) { $names += 'ExecEnvSbl' }
    if ($value -band 8) { $names += 'MhiReady' }
    if ($value -band 16) { $names += 'ExecEnvFw' }
    if (-not $names) { return "$Hex (none)" }
    return "$Hex ($($names -join ','))"
}

if ($PSBoundParameters.ContainsKey('RawDump')) {
    Convert-Dump -Bytes $RawDump
    return
}

$info = Get-NcmKey
if (-not $info) { 'device key not found'; exit 1 }

$deadline = (Get-Date).AddSeconds($WaitSeconds)
do {
    $raw = $null
    try { $raw = Get-ItemPropertyValue -LiteralPath $info.Path -Name 'Ncm865BootProbeResult' -ErrorAction Stop } catch { }
    if ($raw -and $raw.Length -ge $totalBytes) { break }
    if ($WaitSeconds -gt 0 -and (Get-Date) -lt $deadline) { Start-Sleep -Seconds 5 } else { break }
} while ($true)

if (-not $raw) { 'Ncm865BootProbeResult not present'; exit 2 }
if ($raw.Length -lt $totalBytes) { "result too short: $($raw.Length) bytes (need $totalBytes)"; exit 3 }

$dump = Convert-Dump -Bytes $raw
if (-not $dump) { "unrecognized probe dump: $($raw.Length) bytes"; exit 3 }
$state = Get-PnpDeviceProperty -InstanceId $info.Device.InstanceId `
    -KeyName DEVPKEY_Device_ProblemCode,DEVPKEY_Device_DriverVersion,DEVPKEY_Device_DriverInfPath |
    Select-Object KeyName, Data

'=== device ==='
$state | Format-Table -AutoSize | Out-String -Width 200
'=== BAR0 (initial) ==='
$dump.Bar0.GetEnumerator() | ForEach-Object { '{0} = {1}' -f $_.Key, $_.Value }
'=== BHI (initial) ==='
$dump.Bhi.GetEnumerator() | ForEach-Object { '{0} = {1}' -f $_.Key, $_.Value }
'=== BHIe (initial) ==='
$dump.Bhie.GetEnumerator() | ForEach-Object { '{0} = {1}' -f $_.Key, $_.Value }
'=== MHI core block (after reset) ==='
$dump.MhiCore.GetEnumerator() | ForEach-Object { '{0} = {1}' -f $_.Key, $_.Value }
'=== phases ==='
foreach ($name in $dump.Attempts.Keys) {
    $entry = $dump.Attempts[$name]
    "[$name]"
    $entry.GetEnumerator() | ForEach-Object {
        $text = $_.Value
        if ($_.Key -eq 'Status') { $text = Get-StatusText -Hex $text }
        if ($_.Key -eq 'Flags') { $text = Get-FlagText -Hex $text }
        '  {0} = {1}' -f $_.Key, $text
    }
}
if ($dump.Mhi) {
    '=== READY -> M0 ==='
    $dump.Mhi.GetEnumerator() | ForEach-Object { '{0} = {1}' -f $_.Key, $_.Value }
}
if ($dump.Command) {
    '=== MHI NOP ==='
    $dump.Command.GetEnumerator() | ForEach-Object { '{0} = {1}' -f $_.Key, $_.Value }
}
if ($dump.Ipcr) {
    '=== MHI IPCR / QRTR ==='
    $dump.Ipcr.GetEnumerator() | ForEach-Object { '{0} = {1}' -f $_.Key, $_.Value }
}
if ($dump.Trace) {
    '=== QMI trace ==='
    $dump.Trace.GetEnumerator() | ForEach-Object { '{0}: {1}' -f $_.Key, $_.Value }
}
$wireRaw = Get-ItemPropertyValue -LiteralPath $info.Path -Name 'Ncm865QmiWireResult' -ErrorAction SilentlyContinue
if ($wireRaw) {
    $wire = Convert-Wire -Bytes $wireRaw
    if ($wire) {
        '=== QMI wire capture ==='
        $wire.PSObject.Properties | ForEach-Object { '{0} = {1}' -f $_.Name, $_.Value }
    }
}
$rddmRaw = Get-ItemPropertyValue -LiteralPath $info.Path -Name 'Ncm865RddmResult' -ErrorAction SilentlyContinue
if ($rddmRaw) {
    $rddm = Convert-Rddm -Bytes $rddmRaw
    if ($rddm) {
        '=== RDDM evidence ==='
        $rddm.PSObject.Properties | ForEach-Object { '{0} = {1}' -f $_.Name, $_.Value }
    }
}
'=== final ==='
$dump.Final.GetEnumerator() | ForEach-Object {
    $text = $_.Value
    if ($_.Key -eq 'Status' -or $_.Key -eq 'ResetStatus') { $text = Get-StatusText -Hex $text }
    '{0} = {1}' -f $_.Key, $text
}
