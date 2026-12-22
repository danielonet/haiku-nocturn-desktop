#!/bin/sh
# Nocturne bootstrap. Run it on Haiku or RenkuOS (x86_64) to fetch Nocturne from GitHub and install it:
#
#   curl -fsSL https://raw.githubusercontent.com/danielonet/haiku-nocturn-desktop/main/get-nocturne.sh | sh
#   curl -fsSL https://raw.githubusercontent.com/danielonet/haiku-nocturn-desktop/main/get-nocturne.sh | sh -s -- --extras
#
# Options after "--" go to install.sh (see ./install.sh --help). The first run clones the
# repository to ~/nocturne (a shallow clone); later runs update it, then install again.
# Set NOCTURNE_DIR to use another folder and NOCTURNE_BRANCH to use another branch.
set -e

repo="https://github.com/danielonet/haiku-nocturn-desktop.git"
dir="${NOCTURNE_DIR:-$HOME/nocturne}"
branch="${NOCTURNE_BRANCH:-main}"

[ "$(uname -s)" = "Haiku" ] || { echo "Nocturne installs on Haiku and RenkuOS only." >&2; exit 1; }

command -v git >/dev/null || pkgman install -y git

if [ -d "$dir/.git" ]; then
	echo "== Updating $dir"
	git -C "$dir" fetch -q --depth 1 origin "$branch"
	git -C "$dir" reset -q --hard FETCH_HEAD
else
	echo "== Fetching Nocturne into $dir"
	git clone -q --depth 1 --branch "$branch" "$repo" "$dir"
fi

cd "$dir"
exec sh ./install.sh "$@"
