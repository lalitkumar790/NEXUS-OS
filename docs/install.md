# Wireless install (development)
Connect to NEXUS Wi-Fi. In serial monitor send uppercase I to obtain a one-use token valid for 60 seconds. Run:

```sh
curl -H 'X-Nexus-Token: TOKEN' -F 'file=@apps/reaction.nex' 'http://192.168.4.1/install?id=reaction'
```
Visit http://192.168.4.1/apps. Packages are self-contained HTML, maximum 32 KiB, isolated by CSP. Existing IDs cannot be overwritten yet. No hardware APIs are granted. Open Wi-Fi and HTTP are not confidential; use a controlled development environment. LittleFS must already be formatted (initial uploadfs may erase existing data). Physical approval, authenticated transport, signed packages, upgrade and rollback are future work. Firmware build and hardware verification pending.
