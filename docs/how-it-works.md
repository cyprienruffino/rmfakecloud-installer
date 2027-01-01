# How the rmfakecloud installer works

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

