# Citadels Night (local)

Runs the "Citadels Night" web app on your own machine instead of claude.ai, so it works over a LAN with no internet account needed. It's the same page, unmodified — this just swaps in a small local server in place of Claude's `db`/`user` capabilities.

## Run it

```
cd web
npm install
npm start
```

This starts a server on port 8080 (pass a different port as an argument, e.g. `npm start -- 9000` or `node server.js 9000`).

Everyone — including the host — opens the printed URL in a browser:
- On the host's machine: `http://localhost:8080/`
- Everyone else on the same LAN: `http://<host machine's IP>:8080/`

First visit asks for a name; it's remembered in that browser (`localStorage`), so reopening the page keeps the same identity. From there it's the normal Citadels Night lobby: join, start, play.

## Notes

- Game state lives only in the server's memory. Restarting `server.js` ends any game in progress.
- There's no access control on the WebSocket — any connected client can, in principle, ask for another player's hand or secret character. Fine for a LAN game night among friends; don't expose this server to the open internet.
