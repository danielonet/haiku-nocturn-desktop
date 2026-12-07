Nocturne screen saver images

The photos the Nocturne screen saver shows, in three groups, one folder each:

  images/Night sky        Milky Way, star trails and auroras
  images/Lighthouses      lighthouses at night, dusk and dawn
  images/Winter forest    snowy and frosted woods

There are 12 photos in each group, all from Wikimedia Commons. Each one is
free to use and share under CC0, CC-BY, CC-BY-SA or the public domain.
images/CREDITS.txt names the author, license and source of every photo, and
each file keeps its credit in its name and its EXIF data. The license texts
are in licenses/.

The screen saver add-on itself is not written yet. When it ships, these
images go into a package of their own, nocturne_screensaver_images, so the
add-on stays small. Until then they can be used as wallpapers.

To change the set, edit images.tsv and run:

  python3 make_images.py

It needs Python 3 and Pillow. It downloads each source (cached in
build/image-sources), crops where the list says so, scales to fit 1920x1200,
writes the credits and refreshes images/. Only add photos whose license
allows sharing and changes, such as CC0, CC-BY, CC-BY-SA or the Unsplash
License, and none that show people who can be recognized.

Project: https://github.com/danielonet/haiku-nocturn-desktop
