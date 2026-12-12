# Tunnel fallback

The client can use direct-IP and tunnel fallbacks for server hostnames under
`*.mumble-voip.com`. The root domain `mumble-voip.com`, unrelated domains, and
similar-looking names are not eligible. In normal mode, it tries the requested
server hostname, the IP addresses configured for that exact hostname, then the
enabled tunnels. It makes up to five TCP attempts across the hostname's resolved
addresses before moving to its configured IPs. A DNS failure moves to the IPs
immediately. Certificate errors and server authentication rejections do not
trigger fallback. IP fallback connections still verify TLS against the original
server hostname.

Enable **Force tunnel for Mumble VoIP domains** in **Settings → Tunnels** to skip
the server hostname and its direct IP addresses and try only enabled tunnels.
In this mode, the client never returns to the original server if all tunnel
attempts fail. The mode requires at least one enabled tunnel and only applies to
the supported subdomains.

After a successful connection through a tunnel, that route is remembered for
the server and port and tried before the other tunnels on the next connection,
provided it remains enabled and available. The user-selected default tunnel
always takes priority among tunnel routes. In normal mode the server hostname
is still attempted first, followed by its direct IPs; the configured default
and then the remembered tunnel and other enabled tunnels remain as fallbacks.
Within a tunnel route, its hostname is tried before its mapped IPs. After a tunnel connection is
synchronized, the measured TCP round-trip time of that tunnel is stored as the
server's cached ping and shown the next time the server list opens. A value is
only stored after the server has answered a ping on the established connection.

Tunnels can be hostnames or IPv4 literals. For a tunnel hostname with configured
IP addresses, the client tries the hostname and then those IPs before moving to
the next tunnel. IP literals are connected to directly, without a DNS or SRV
lookup, but their TLS certificate is still verified against the original
server name. Tunnel endpoints use the requested Mumble server port; port
`13546` is only used to download the list. The last successful direct IP or
tunnel endpoint is remembered and tried first next time, as long as it remains
in the downloaded configuration. Use **Forget all saved tunnel routes** in
**Settings → Tunnels** to clear every remembered route.

Configure this behavior in **Settings → Tunnels**. Tunnel choices and the
default tunnel are stored in the normal Mumble settings. The client downloads
the list at startup and the **Refresh now** button requests an immediate
update. It tries `routesync.mumble-voip.com` first, then the repository's
GitHub-hosted list if routesync is unavailable or returns invalid data. The
GitHub copy is fetched over HTTPS from
`https://raw.githubusercontent.com/DmitriyKok/mumble-voip-client/main/tunnels.json`.
The last valid list is cached as `tunnels.json` in Mumble's data directory and
is kept if both sources fail. If neither the cache nor a downloaded list is
valid, the client uses its built-in list:

- `tunnel-fi.mumble-voip.com`
- `tunnel-fr.mumble-voip.com`
- `tunnel-pl.mumble-voip.com`
- `193.84.2.244`
- `151.80.146.209`
- `151.243.196.13`

The repository's published list currently contains the three hostname tunnels,
their direct IP fallbacks, and current direct addresses for `s1` and `s2`.

The routesync list is fetched over HTTPS from
`https://routesync.mumble-voip.com:13546/tunnels.json`. Both sources use this
schema:

```json
{
  "version": 1,
  "tunnels": [
    "tunnel-fi.mumble-voip.com",
    "tunnel-fr.mumble-voip.com",
    "tunnel-pl.mumble-voip.com"
  ],
  "direct": {
    "s1.mumble-voip.com": ["198.51.100.10"],
    "s2.mumble-voip.com": ["198.51.100.11", "198.51.100.12"]
  },
  "tunnelIps": {
    "tunnel-fi.mumble-voip.com": ["193.84.2.244"],
    "tunnel-fr.mumble-voip.com": ["151.80.146.209"],
    "tunnel-pl.mumble-voip.com": ["151.243.196.13"]
  }
}
```

The examples use documentation-only IP ranges; replace them with the actual
server addresses. The order of `tunnels` controls priority after the
user-selected default and remembered endpoint. Entries must be unique
`tunnel-*.mumble-voip.com` hostnames or IPv4 literals; an invalid entry rejects
the entire document. The optional `direct` map associates a server subdomain
with up to four IPv4 addresses. `tunnelIps` associates a listed tunnel hostname
with up to four IPv4 addresses. Invalid entries in either optional map are
ignored without rejecting the tunnel list. Map keys are case-insensitive and a
trailing dot is normalized. A valid empty `tunnels` array disables automatic
fallback until a non-empty list is published. If forced tunnel mode is enabled,
an empty list causes the connection to fail without trying the original server.

For custom builds, `-DMUMBLE_VERSION_SUFFIX=mumble-voip` appends
`-mumble-voip` to the displayed release string without changing the numeric
protocol version.
