#!/usr/bin/env python3
import zlib
import struct

def write_png(filename, width, height):
    # PNG Signature
    png_sig = b'\x89PNG\r\n\x1a\n'
    
    # IHDR chunk: width, height, 8 bit depth, 2 (RGB), 0 compression, 0 filter, 0 interlace
    ihdr_data = struct.pack('>IIBBBBB', width, height, 8, 2, 0, 0, 0)
    ihdr_crc = zlib.crc32(b'IHDR' + ihdr_data)
    ihdr_chunk = struct.pack('>I', len(ihdr_data)) + b'IHDR' + ihdr_data + struct.pack('>I', ihdr_crc)
    
    # Raw RGB image data with filter byte (0) per scanline
    raw_data = bytearray()
    cx, cy = width / 2, height / 2
    for y in range(height):
        raw_data.append(0) # filter type 0 (None)
        for x in range(width):
            r, g, b = 15, 23, 42 # Dark slate #0f172a
            dist_sq = (x - cx)**2 + (y - cy)**2
            if dist_sq < 25000:
                intensity = 1.0 - (dist_sq / 25000.0)
                r = int(r + intensity * 60)
                g = int(g + intensity * 120)
                b = int(b + intensity * 200)
            
            # Simple X shape in center
            if abs(x - cx - (y - cy)) < 12 or abs(x - cx + (y - cy)) < 12:
                if abs(x - cx) < 60 and abs(y - cy) < 60:
                    r, g, b = 88, 166, 255
            
            raw_data.extend([min(255, max(0, r)), min(255, max(0, g)), min(255, max(0, b))])
            
    compressed = zlib.compress(bytes(raw_data), level=9)
    idat_crc = zlib.crc32(b'IDAT' + compressed)
    idat_chunk = struct.pack('>I', len(compressed)) + b'IDAT' + compressed + struct.pack('>I', idat_crc)
    
    # IEND chunk
    iend_crc = zlib.crc32(b'IEND')
    iend_chunk = struct.pack('>I', 0) + b'IEND' + struct.pack('>I', iend_crc)
    
    with open(filename, 'wb') as f:
        f.write(png_sig + ihdr_chunk + idat_chunk + iend_chunk)

print("Generating real PNG splash image...")
write_png("splash.png", 640, 480)
print("Done.")
