# rmfakecloud installer

Switch a reMarkable Paper Pro or Paper Pro Move between reMarkable's cloud
and your own [rmfakecloud](https://github.com/ddvk/rmfakecloud) server,
from the tablet.

## Features

- **One tap** to switch to your server, and one to switch back.
- **Both clouds keep their sign-in and sync state**: switching back needs no
  new sign-in, and neither cloud sees the other's changes as deletions.
- **After an OS update**, which undoes the switch, the app offers to set it
  up again.
- **Over SSH** too, for when the tablet's screen isn't an option.

**It changes the system partition** when you switch: it installs
[rmfakecloud-proxy](https://github.com/ddvk/rmfakecloud-proxy) as a
service, points reMarkable's cloud addresses at it in `/etc/hosts`, and
adds a certificate authority, generated on the tablet, to the trusted ones.
Switching back removes all three.

## Install

You need a tablet in developer mode, with
[xovi](https://github.com/asivery/xovi) and
[AppLoad](https://github.com/asivery/rm-appload). The easiest way to get
them is [Vellum](https://github.com/vellum-dev/vellum-cli):
`vellum add appload`.

Then, from a PC, with the tablet connected over USB (or use its Wi-Fi
address instead of `10.11.99.1`):

```sh
curl -L https://github.com/cyprienruffino/rmfakecloud-installer/releases/latest/download/rmfakecloud-installer-aarch64.tar.gz | ssh root@10.11.99.1 'tar -xzf - -C /home/root/xovi/exthome/appload/'
```

Then give it your server's address (its `STORAGE_URL`), in the proxy's
config:

```sh
ssh root@10.11.99.1 'mkdir -p /home/root/.config/rmfakecloud-installer && cat > /home/root/.config/rmfakecloud-installer/proxy.yaml' <<EOF
upstream: https://rmfakecloud.example.com
addr: 127.0.0.1:443
cert: /home/root/.local/state/rmfakecloud-installer/proxy.bundle.crt
key: /home/root/.local/state/rmfakecloud-installer/proxy.key
EOF
```

and tap **Reload** in AppLoad's menu. SSH asks for the tablet's password,
shown in Settings, on the *Copyrights and licenses* page.

- **Update**: run the same command, with the app closed.
- **Uninstall**: switch back to reMarkable's cloud in the app first, then `ssh root@10.11.99.1 rm -r /home/root/xovi/exthome/appload/rmfakecloud-installer`.

### With reNix

If you use [reNix](https://github.com/cyprienruffino/reNix), it's built
in, and writes the proxy's config:

```nix
remarkable.rmfakecloud = {
  enable = true;
  url = "https://rmfakecloud.example.com";   # the server's STORAGE_URL
};
```

A switch changes nothing else on the tablet. For a client certificate
(mTLS), set `clientCertificate` and `clientKey`: their paths on the tablet.

## Use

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

## More

[docs/how-it-works.md](docs/how-it-works.md): how it differs from
rmfakecloud's own installer, and known server issues.

## Licence

MIT.
