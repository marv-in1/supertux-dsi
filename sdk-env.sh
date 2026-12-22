# BlocksDS SDK Environment (sudo-frei aus skylyrac/blocksds:slim extrahiert)
# /tmp/w: musl-Loader + -Libs + Symlink auf die SDK (space-freier Pfad)
# WICHTIG: LD_LIBRARY_PATH/LD_PRELOAD entfernen (musl-Tools wuerden sonst
# glibc-Libs der Desktop-App laden und crashen)
export BLOCKSDS="/tmp/w/blocksds"
export PATH="$PWD/.sdk/wrap:$PATH"
unset LD_LIBRARY_PATH LD_PRELOAD
