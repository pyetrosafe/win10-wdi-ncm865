import importlib.util
import struct
import unittest
from pathlib import Path

spec = importlib.util.spec_from_file_location(
    "decode_wmi", Path(__file__).with_name("decode-wmi.py")
)
decoder = importlib.util.module_from_spec(spec)
spec.loader.exec_module(decoder)


def event(body, event_id=1, endpoint=2, flags=0, trailer=b""):
    payload = struct.pack("<I", event_id) + body + trailer
    return struct.pack("<II", endpoint | flags << 8 | len(payload) << 16,
                       len(trailer) if trailer else 0) + payload


class TestDecode(unittest.TestCase):
    def test_empty_tlv_and_trailer(self):
        body = struct.pack("<I", 0x12 << 16)
        decoded = decoder.decode_event(event(body, flags=2, trailer=b"\0" * 4))
        self.assertEqual(decoded[0:4], (2, 2, 1, 4))
        self.assertEqual(decoded[4], [(0x12, b"")])

    def test_truncated_tlv(self):
        body = struct.pack("<I", (0x20 << 16) | 16) + b"short"
        with self.assertRaises(ValueError):
            decoder.decode_event(event(body))

    def test_truncated_payload(self):
        with self.assertRaises(ValueError):
            decoder.decode_event(struct.pack("<III", 0x100002, 0, 1))

    def test_short_frame(self):
        with self.assertRaises(ValueError):
            decoder.decode_event(b"\0" * 8)


if __name__ == "__main__":
    unittest.main()
