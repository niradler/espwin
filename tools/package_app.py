#!/usr/bin/env python3

import argparse
import json
import zipfile
import os
import sys
from pathlib import Path

def package_app(elf_path, manifest_path, icon_path, output_path):
    if not os.path.exists(elf_path):
        print(f"Error: ELF file not found: {elf_path}")
        return False
    
    if not os.path.exists(manifest_path):
        print(f"Error: Manifest file not found: {manifest_path}")
        return False
    
    with open(manifest_path, 'r') as f:
        try:
            manifest = json.load(f)
            print(f"Packaging app: {manifest.get('name', 'Unknown')}")
        except json.JSONDecodeError as e:
            print(f"Error: Invalid manifest JSON: {e}")
            return False
    
    with zipfile.ZipFile(output_path, 'w', zipfile.ZIP_DEFLATED) as zipf:
        zipf.write(elf_path, 'app.elf')
        print(f"  Added: app.elf")
        
        zipf.write(manifest_path, 'manifest.json')
        print(f"  Added: manifest.json")
        
        if icon_path and os.path.exists(icon_path):
            zipf.write(icon_path, 'icon.png')
            print(f"  Added: icon.png")
    
    file_size = os.path.getsize(output_path)
    print(f"\nPackage created: {output_path}")
    print(f"Size: {file_size / 1024:.2f} KB")
    
    return True

def main():
    parser = argparse.ArgumentParser(
        description='Package ESPWin app as .app file',
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog='''
Example:
  python package_app.py \\
    --elf build/hello_world.elf \\
    --manifest manifest.json \\
    --icon icon.png \\
    --output hello_world.app
        '''
    )
    
    parser.add_argument('--elf', required=True, help='Path to compiled ELF file')
    parser.add_argument('--manifest', required=True, help='Path to manifest.json')
    parser.add_argument('--icon', help='Path to icon.png (64x64)')
    parser.add_argument('--output', required=True, help='Output .app file path')
    
    args = parser.parse_args()
    
    success = package_app(args.elf, args.manifest, args.icon, args.output)
    sys.exit(0 if success else 1)

if __name__ == '__main__':
    main()

