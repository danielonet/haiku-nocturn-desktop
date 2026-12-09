Nocturne screen saver images

The photos the Nocturne screen saver shows, in five groups, one folder each:

  images/Night sky        Milky Way, star trails and auroras
  images/Lighthouses      lighthouses at night, dusk and dawn
  images/Winter forest    snowy and frosted woods
  images/Rain             rain on windows, wet streets and storm clouds
  images/Forest           sunlit and misty woods, for dry days

There are 12 photos in each group, all from Wikimedia Commons. Each one is
free to use and share under CC0, CC-BY, CC-BY-SA or the public domain.
images/CREDITS.txt names the author, license and source of every photo, and
each file keeps its credit in its name and its EXIF data. The license texts
are in licenses/.

build.sh, run on Haiku, makes two data packages from the photos:

  nocturne_screensaver_images  these 60 photos
  nocturne_screensaver_extras  the extension pack: 60 more, 20 per group
                               (see ../nocturne_screensaver_extras),
                               optional, requires nocturne_screensaver_images

Both install into one folder per group in

  /boot/system/data/artwork/screensaver/nocturne

so the extension pack's photos join the standard ones. Each package keeps
its credits next to the photos (CREDITS.txt and CREDITS extension pack.txt)
and its license texts in /boot/system/documentation/packages/<package>.

The screen saver add-on itself is not written yet; the photos stay in their
own packages so the add-on stays small. Until it ships, they can be used as
wallpapers: in Backgrounds choose Image > Other..., then open screensaver
and nocturne.

To change the set, edit images.tsv and run:

  python3 make_images.py                                  (this folder)
  python3 make_images.py ../nocturne_screensaver_extras  (the extension pack)

It needs Python 3 and Pillow. It downloads each source (cached in
build/image-sources), crops where the list says so, scales to fit 1920x1200,
writes the credits and refreshes images/. Only add photos whose license
allows sharing and changes, such as CC0, CC-BY, CC-BY-SA or the Unsplash
License, and none that show people who can be recognized.

Project: https://github.com/danielonet/haiku-nocturn-desktop
