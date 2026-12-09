Nocturne screen saver extension pack

An optional pack of 60 more photos for the screen saver: 20 for each of the
three of the five groups of the standard set (night sky, lighthouses and winter forest).
With it installed, each group has 32 photos, and Nocturne Settings lets the
user turn single photos on or off.

The photos are in images/, one folder per group, with CREDITS.txt naming
the title, author, license and source page on Wikimedia Commons of each one.
Every photo is free to use and share under CC0, CC-BY, CC-BY-SA or the public
domain, and none shows people who can be recognized. The license texts are
in licenses/. Each photo also keeps its credit in its file name and its EXIF
data.

To rebuild images/ after changing images.tsv, run from this folder:

  python3 ../nocturne_screensaver/make_images.py .

It needs Python 3 and Pillow, downloads each photo once (cached in
build/image-sources) and scales it to fit 1920x1200.

To make the package, run ../nocturne_screensaver/build.sh on Haiku. It
installs the photos into the same group folders as the standard set, in
/boot/system/data/artwork/screensaver/nocturne.

Project: https://github.com/danielonet/haiku-nocturn-desktop
