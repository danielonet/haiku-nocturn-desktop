Nocturne desktop

These packages install the apps and wallpapers that come with the Nocturne
desktop for Haiku. The app packages contain no programs themselves: they list
the apps as requirements, and pkgman installs them from HaikuDepot.

  nocturne_desktop         the apps installed with Nocturne, plus the wallpapers
  nocturne_wallpapers      twelve dark wallpapers (space and Pepper&Carrot art)
  nocturne_desktop_extras  optional apps, such as LibreOffice

To use a wallpaper, open Backgrounds, choose Image > Other..., then open the
folders wallpaper > nocturne. They are installed in:

  /boot/system/data/artwork/wallpaper/nocturne

CREDITS.txt in that folder names the author, license and source of each
image. They are free to use and share under CC-BY 4.0 or the Unsplash
License; the license texts are in /boot/system/data/licenses.

See which apps a package includes with:  pkgman info <package name>
(or open it in HaikuDepot)

Project: https://github.com/danielonet/haiku-nocturn-desktop
