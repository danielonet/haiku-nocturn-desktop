Nocturne screen saver extension pack

An optional pack of 60 more photos for the screen saver: 20 for each of the
three groups of the standard set (night sky, lighthouses and winter forest).
With it installed, each group has 32 photos, and Nocturne Settings lets the
user turn single photos on or off.

Status: the photos are chosen but not built yet. images.tsv lists each one
with its title, author, license and source page on Wikimedia Commons. Every
photo is free to use and share under CC0, CC-BY, CC-BY-SA or the public
domain, and none shows people who can be recognized. The license texts are
in licenses/.

To build the images/ folder and CREDITS.txt, run from this folder:

  python3 ../nocturne_screensaver/make_images.py .

It needs Python 3 and Pillow, downloads each photo once (cached in
build/image-sources) and scales it to fit 1920x1200. Expect about 30 MB.

Project: https://github.com/danielonet/haiku-nocturn-desktop
