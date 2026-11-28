# Simple image to binary converter used for the MBR payload of VineMEMZ

# The binary data contains the list of used colors and the raw pixel data.
# It is optimized for VGA mode 13h, so the image resolution has to be 320x200
# and the colors are reduced to 256 18-bit ones. No dithering is used, so
# complex pictures look like crap.

import sys, math, struct, os
from PIL import Image

colors = []

# Only the order of two distances is ever looked at, so the square root can be
# skipped without changing which color gets picked.
def color_distance_sq(a, b):
	return (a[0]-b[0])**2 + (a[1]-b[1])**2 + (a[2]-b[2])**2

# Every pixel color is looked up at least once, remember the result per color
nearestColors = {}

def nearest_color(color):
	if not colors:
		return 0
	
	if color in nearestColors:
		return nearestColors[color]
	
	nearest = 0
	nearest_distance = color_distance_sq(color, colors[0])
	
	for i in xrange(1, len(colors)):
		distance = color_distance_sq(color, colors[i])
		if distance < nearest_distance:
			nearest_distance = distance
			nearest = i
	
	nearestColors[color] = nearest
	
	return nearest

img = Image.open(sys.argv[1]).convert("RGB")
w, h = img.size

# Generate the color table. The colors are counted in a dict, and the order in
# which they first appeared is kept because equally used colors are sorted by it
colorCounts = {}
colorOrder = []

for y in xrange(h):
	for x in xrange(w):
		color = img.getpixel((x, y))
		
		if color in colorCounts:
			colorCounts[color] += 1
		else:
			colorCounts[color] = 1
			colorOrder.append(color)
			
# Get the most used colors (at most 256)
colors = sorted(colorOrder, key=lambda c: colorCounts[c], reverse=True)[:255]
print colors

# Write the color table information
buf = chr(len(colors)) + "".join([chr(c[0]/4) + chr(c[1]/4) + chr(c[2]/4) for c in colors])

# Write the pixel data
for y in xrange(h):
	for x in xrange(w):
		color = img.getpixel((x, y))
		buf += chr(nearest_color(color))
		
img.close()
	
# Save the shit!
with open(sys.argv[2], "wb") as out:
	out.write(buf)