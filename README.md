# rmfakecloud installer

Switch a reMarkable Paper Pro or Paper Pro Move between reMarkable's cloud
and your own [rmfakecloud](https://github.com/ddvk/rmfakecloud) server, from
the tablet. An [AppLoad](https://github.com/asivery/rm-appload) app, for
[reNix](https://github.com/cyprienruffino/reNix).

## Installing

With reNix, in your tablet's configuration:

```nix
remarkable.rmfakecloud = {
  enable = true;
  url = "https://rmfakecloud.example.com";   # the server's STORAGE_URL
};
```

This installs the app, with
[rmfakecloud-proxy](https://github.com/ddvk/rmfakecloud-proxy) and the
proxy's config. A switch changes nothing else on the tablet.

## Using it

Open **rmfakecloud installer** in AppLoad. It shows the cloud in use and
what is set up. Every button asks for a second tap to confirm.

- **Switch to rmfakecloud** sets up three things on the root filesystem,
  then restarts xochitl:
  - the proxy, a service started at boot, which sends the tablet's
    requests for reMarkable's servers to yours;
  - `/etc/hosts` entries that point reMarkable's cloud addresses at the
    proxy;
  - a CA that signed the proxy's certificate, generated on the tablet and
    added to the trusted ones.

  Then sign in from Settings, under Account, with a code from rmfakecloud's
  web UI.
- **Switch back to reMarkable's cloud** removes the three, and restarts
  xochitl.
- **Restart the proxy**, after a change to its config.

Switching closes the app and open documents. Your documents stay on the
tablet. Documents new since you last used the cloud you switch to upload to
it. Documents you edited meanwhile only upload the next time you edit them:
xochitl's sync only sees a change when it's made. A stroke added and erased
is enough.

If a switch is interrupted (the tablet restarting halfway, say), the saved
sign-in of the cloud you switch back to may no longer be accepted. Sign in
again from Settings, under Account: your documents stay on the tablet.

Each cloud's sign-in and sync state are set aside while you use the other.
Switching back doesn't need a new sign-in, and neither cloud sees the
other's changes as deletions.

An OS update replaces the root filesystem, and with it the three. The app
then offers **Set up again**.

Over SSH, as root, the app's backend does the same:

```
~/xovi/exthome/appload/rmfakecloud-installer/backend/rmfakecloud-installer status|on|off|restart
```

## Notes

- rmfakecloud's own installer, and Vellum's package of it, unmount `/etc`
  (`umount -R /etc`). That also unmounts what's mounted inside it, such as
  dropbear's SSH host keys and xovi's xochitl drop-in. This app never
  unmounts anything: it writes through a bind mount of `/`, and through the
  `/etc` overlay, so its changes take effect at once.
- The proxy answers the tablet over HTTP/1.1 only. Over HTTP/2, the sync's
  parallel uploads share one connection, and those left waiting behind a
  slow upload are aborted by the tablet after 30 seconds without progress.
- On OS 3.29, rmfakecloud 0.0.34 and earlier can't serve an account with no
  documents yet ("Invalid generation value '0'"). Upload one document
  through its web UI first.
- The proxy can present a client certificate to the server (mTLS), with
  `remarkable.rmfakecloud.clientCertificate` and `clientKey`: their paths on
  the tablet.

## Licence

MIT.
