#!/usr/bin/env python3
import struct

def write_tga(filename, width, height, text):
    # Uncompressed True-Color TGA
    # Header: id_length(0), color_map_type(0), image_type(2 for uncompressed true-color)
    header = bytearray([0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0])
    
    # Width and height (little endian)
    header += struct.pack('<HH', width, height)
    
    # Bits per pixel (24) and image descriptor (0)
    header += bytearray([24, 0])
    
    with open(filename, 'wb') as f:
        f.write(header)
        
        # We will write a dark gradient and some basic shape for the logo
        for y in range(height):
            for x in range(width):
                # Calculate color
                # BGR format
                
                # Dark background
                b, g, r = 25, 20, 20
                
                # Gradient based on distance from center
                cx = width / 2
                cy = height / 2
                dist_sq = ((x - cx) ** 2 + (y - cy) ** 2)
                
                if dist_sq < 20000:
                    intensity = 1.0 - (dist_sq / 20000.0)
                    r = int(r + intensity * 100)
                    g = int(g + intensity * 150)
                    b = int(b + intensity * 200)
                
                # "XROS" text is hard to draw pixel by pixel without a font library
                # So we'll draw a distinctive glowing shape instead.
                # A cross shape for 'X'
                if abs(x - cx) < 15 and abs(y - cy) < 60:
                    b, g, r = 255, 100, 100
                if abs(x - cx) < 60 and abs(y - cy) < 15:
                    b, g, r = 255, 100, 100

                # clamp
                b = min(255, max(0, b))
                g = min(255, max(0, g))
                r = min(255, max(0, r))
                
                f.write(bytes([b, g, r]))

print("Generating TGA splash...")
write_tga("splash.tga", 640, 480, "XROS")
print("Done.")
