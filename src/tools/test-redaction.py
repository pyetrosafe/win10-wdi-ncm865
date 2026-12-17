"""Static regression check: every byte-array evidence field is redacted."""
from pathlib import Path
import re

root = Path(__file__).resolve().parent.parent
header = (root / "mhiboot.h").read_text(encoding="utf-8")
source = (root / "wdi" / "diagnostic.c").read_text(encoding="utf-8")

def fields_before(name: str) -> list[str]:
    prefix = header.split("} " + name + ";", 1)[0]
    body = prefix[prefix.rfind("typedef struct {") :]
    return re.findall(r"\bUCHAR\s+(\w+)\s*\[", body)

function = source.split("static VOID NcmRedactProbeEvidence", 1)[1].split(
    "\n}\n", 1
)[0]
for struct, variable in (("NcmQmiWireEvidence", "wire"), ("NcmRddmEvidence", "rddm")):
    fields = fields_before(struct)
    assert fields, f"no byte arrays found for {struct}"
    missing = [name for name in fields if f"NCM_CLEAR_FIELD({variable}->{name})" not in function]
    assert not missing, f"{struct} byte arrays not redacted: {missing}"

probe = source.split("static VOID NcmWriteBootProbe", 1)[1].split(
    "\n}\n", 1
)[0]
assert probe.index("NcmRunBootProbe") < probe.index("NcmRedactProbeEvidence")
assert probe.index("NcmRedactProbeEvidence") < probe.index("ZwSetValueKey(key, &rddmName")
assert probe.index("NcmRedactProbeEvidence") < probe.index("ZwSetValueKey(key, &wireName")
collector = (root / "run-boot-probe.ps1").read_text(encoding="utf-8")
assert "$wireRaw.Length -ne 59548" in collector
assert "[byte[]]$rddmRaw[0..27]" in collector
assert "Install       = $install" not in collector
assert "Restart       = $restart" not in collector
assert "Select-Object -First 8 TimeCreated, Id, ProviderName, Message" not in collector
print("Probe evidence byte-array redaction checks passed")
