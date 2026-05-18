#!/usr/bin/env python3
"""
tools/provisioner/provision.py
Generates node_id + identity key, sets network key + admin pubkey, writes to
EEPROM via a serial bootloader-mode CLI on the device.

Usage:
  python3 provision.py --port /dev/ttyUSB0 --node-id 0x42 \
      --network-key-hex 0123456789ABCDEF0123456789ABCDEF \
      --admin-pubkey-hex <64hex>
"""
import argparse, os, secrets, sys
import serial

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--port", required=True)
    ap.add_argument("--baud", type=int, default=115200)
    ap.add_argument("--node-id", type=lambda s: int(s, 0), required=True)
    ap.add_argument("--network-key-hex", required=True)
    ap.add_argument("--admin-pubkey-hex", required=True)
    ap.add_argument("--identity-key-hex", default=None,
                    help="optional; auto-generated if absent")
    args = ap.parse_args()

    nk = bytes.fromhex(args.network_key_hex)
    apk = bytes.fromhex(args.admin_pubkey_hex)
    ik = bytes.fromhex(args.identity_key_hex) if args.identity_key_hex else secrets.token_bytes(16)
    if len(nk) != 16: sys.exit("network key must be 16 bytes")
    if len(ik) != 16: sys.exit("identity key must be 16 bytes")

    blob = (args.node_id.to_bytes(4, 'big')
            + nk + ik + apk[:32].ljust(32, b'\0'))

    with serial.Serial(args.port, args.baud, timeout=2) as s:
        s.write(b"prov begin\n")
        s.write(b"prov data " + blob.hex().encode() + b"\n")
        s.write(b"prov commit\n")
        for _ in range(5):
            line = s.readline().decode(errors='ignore').strip()
            if line: print(line)
    print(f"provisioned node 0x{args.node_id:08X}")

if __name__ == "__main__":
    main()
