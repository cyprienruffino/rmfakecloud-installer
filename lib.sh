# Helpers for rmfakecloud-installer.sh, from reNix's installer
# (https://github.com/cyprienruffino/reNix, installer/lib.sh). Sourced.
#
# The tablet's / is read-only, and /etc is an overlay on a tmpfs, reset at
# every reboot. What must survive a reboot goes into the real root
# filesystem, written through a bind mount of / alone. That mount shows the
# real /etc beneath the overlay, which stays as it is, with the mounts
# nested in it (xovi's xochitl drop-in, dropbear's keys) untouched. An OS
# update replaces the root filesystem.

log() { printf '\033[1m==> %s\033[0m\n' "$*"; }
warn() { printf '\033[1;33mwarning:\033[0m %s\n' "$*" >&2; }
die() { printf '\033[1;31merror:\033[0m %s\n' "$*" >&2; exit 1; }

check_tablet() {
    [ "$(id -u)" -eq 0 ] || die "run this as root, on the tablet"
    [ "$(uname -m)" = aarch64 ] || die "this is for the reMarkable Paper Pro family (aarch64)"
    grep -q reMarkable /sys/devices/soc0/machine 2>/dev/null \
        || die "this doesn't look like a reMarkable"
}

# Where the real root filesystem is mounted while writable, between
# rootfs_open and rootfs_close
ROOTFS=

rootfs_open() {
    ROOTFS_WAS_RW=0
    grep -q ' / [^ ]* rw[ ,]' /proc/mounts && ROOTFS_WAS_RW=1
    [ "$ROOTFS_WAS_RW" = 1 ] || mount -o remount,rw / || die "can't remount / read-write"
    ROOTFS=$(mktemp -d /tmp/rmfakecloud-installer-rootfs.XXXXXX)
    mount --bind / "$ROOTFS" || { rootfs_close; die "can't bind-mount /"; }
    trap rootfs_close EXIT INT TERM
}

rootfs_close() {
    trap - EXIT INT TERM
    if [ -n "$ROOTFS" ]; then
        umount "$ROOTFS" 2>/dev/null
        rmdir "$ROOTFS" 2>/dev/null
        ROOTFS=
    fi
    sync
    if [ "${ROOTFS_WAS_RW:-0}" = 0 ]; then
        mount -o remount,ro / || warn "/ stayed read-write: remount it with 'mount -o remount,ro /'"
    fi
}
