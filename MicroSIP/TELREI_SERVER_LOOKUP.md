# Telrei app: one app for every server (2026-12-21)

The user types only username, password and client domain. DNS says which server
that domain lives on. No server name is built into the app.

## How the app picks the server

Each time it connects, the app asks DNS about the client domain:

1. SRV record `_sips._tcp.<client domain>`: use its target and port.
2. Otherwise a CNAME record on `<client domain>`: use its target, port 5061.

The target must be a host under telrei.com (edge1.telrei.com, edge3.telrei.com ...).
The app connects to the server by that name over TLS, so each server keeps a
normal certificate for its own name.

If DNS names no server (or is not answering), the app keeps the server that
account used last time. An account that never connected gets the message
"We could not find that domain".

The company directory is loaded from the same server.

## Every client domain needs one DNS record

Simplest, one CNAME per client:

    Type CNAME   Name audi   Target edge3.telrei.com

Or an SRV record (other port, or a backup order):

    Type SRV   Name _sips._tcp.audi   Priority 10   Weight 10   Port 5061   Target edge3.telrei.com

To move a client to another server, change the target.
In Cloudflare these records must be "DNS only" (gray cloud).

## Code

- global.cpp   TelreiServerForDomain()
- mainDlg.cpp  PJAccountAddRaw() calls it before every registration; TelreiDirectoryUrl() uses the result
- AccountDlg.cpp  calls it when the account is saved
- The log line "Telrei server for <domain> is <server>" shows what was chosen.
- TELREI_SIP_SERVER in define.h is no longer used.
