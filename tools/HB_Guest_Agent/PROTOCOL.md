# HBGA/1

ASCII request/response lines over a dedicated full-duplex serial stream (115200 8N1). Send one request at a time. Responses end with CRLF. Do not blindly retry after a timeout; reconnect, PING, query STATUS or explicitly ABORT as appropriate.

| Request | Response |
|---|---|
| PING | HBGA/1 |
| INFO | INFO followed by backend and capabilities |
| PUT path size | OK; starts upload |
| DATA hex | OK; up to 512 decoded bytes |
| END | OK; commits complete upload |
| ABORT | OK; cancels pending upload |
| GET path offset | DATA hex or EOF |
| RUN BUILD / RUN TEST | OK; starts selected script |
| LAUNCH | OK; starts launch script |
| STATUS | IDLE, BUSY or EXIT code |
| QUIT | OK; exits if idle |

Errors are ERR followed by a reason. Maximum file size 8 MiB, paths are relative ASCII components with slash separators. No traversal or device paths. Completed uploads replace the destination; the host reads back and compares uploaded bytes. No encryption or authentication: use private local transports only.

Guest-specific scripts run in the configured workspace and write stdout/stderr to hb-build.log. Only one job at a time. INFO allows future backends to advertise differences. This protocol is independent of QEMU's guest-agent protocol.
