"""Decode WMI event headers captured by diagnostic 0.54 and later.

The binary is the saved Ncm865QmiWireResult, not a firmware image.
This tool reads only; unrecognized TLVs remain hexadecimal data.
"""

import argparse
import struct
from pathlib import Path

EVENT_COUNT_OFFSET = 4740
EVENT_LENGTHS_OFFSET = EVENT_COUNT_OFFSET + 4
EVENT_DATA_OFFSET = EVENT_LENGTHS_OFFSET + 8 * 4
MAX_EVENTS = 8
EVENT_CAPACITY = 2048

NAMES = {
    0x1: "SERVICE_READY",
    0x2: "READY",
    0x3: "SERVICE_AVAILABLE",
    0x4009: "SERVICE_READY_EXT",
    0x4022: "SERVICE_READY_EXT2",
}


def decode_event(raw):
    if len(raw) < 12:
        raise ValueError("event shorter than HTC and WMI headers")
    info, control, wmi = struct.unpack_from("<III", raw)
    endpoint = info & 0xFF
    flags = (info >> 8) & 0xFF
    payload = info >> 16
    if payload < 4 or payload > len(raw) - 8:
        raise ValueError("HTC payload exceeds captured event")
    # HTC trailer length is in control byte 0 when the trailer flag is set.
    trailer = control & 0xFF if flags & 2 else 0
    if trailer > payload - 4:
        raise ValueError("HTC trailer exceeds WMI payload")
    body = memoryview(raw)[12 : 8 + payload - trailer]
    tlvs = []
    offset = 0
    while offset < len(body):
        if len(body) - offset < 4:
            raise ValueError("truncated WMI TLV header")
        header = struct.unpack_from("<I", body, offset)[0]
        length, tag = header & 0xFFFF, header >> 16
        offset += 4
        if length > len(body) - offset:
            raise ValueError("truncated WMI TLV payload")
        tlvs.append((tag, bytes(body[offset : offset + length])))
        offset += length
    return endpoint, flags, wmi & 0xFFFFFF, trailer, tlvs


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("wire", type=Path)
    args = parser.parse_args()
    data = args.wire.read_bytes()
    if len(data) < EVENT_DATA_OFFSET + MAX_EVENTS * EVENT_CAPACITY:
        raise SystemExit("capture does not contain the 0.54 event array")
    count = struct.unpack_from("<I", data, EVENT_COUNT_OFFSET)[0]
    if count > MAX_EVENTS:
        raise SystemExit("invalid event count")
    for i in range(count):
        length = struct.unpack_from("<I", data, EVENT_LENGTHS_OFFSET + 4 * i)[0]
        if length > EVENT_CAPACITY:
            raise SystemExit(f"event {i}: invalid length {length}")
        start = EVENT_DATA_OFFSET + i * EVENT_CAPACITY
        try:
            endpoint, flags, event_id, trailer, tlvs = decode_event(data[start : start + length])
        except ValueError as exc:
            print(f"event {i}: invalid: {exc}")
            continue
        print(
            f"event {i}: endpoint={endpoint} flags=0x{flags:02x} "
            f"id=0x{event_id:x} {NAMES.get(event_id, 'unknown')} "
            f"bytes={length} trailer={trailer}"
        )
        for tag, payload in tlvs:
            print(f"  tag=0x{tag:x} length={len(payload)} prefix={payload[:32].hex()}")
            # Linux v6.12 wmi_service_ready_event: field 9 is RF chain
            # count and field 18 is the number of host-memory requests.
            if event_id == 1 and tag == 0x20 and len(payload) >= 19 * 4:
                chains = struct.unpack_from("<I", payload, 9 * 4)[0]
                mem_requests = struct.unpack_from("<I", payload, 18 * 4)[0]
                print(f"    rf_chains={chains} host_mem_requests={mem_requests}")


if __name__ == "__main__":
    main()
