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
- There's no access control on the WebSocket — any connected client can, in principle, ask for another player's hand or secret character. Fine for a LAN game night among friends; don't expose this server to the open internet without adding real access control first.

## Playing over the internet (GitHub Pages + a free backend host)

GitHub Pages only serves static files, so it can host the page but not the WebSocket server — those need to live in two places that talk to each other.

**1. Deploy the server.** Render's free tier works well (any Node host that supports WebSockets does). This repo includes `render.yaml` at the top level:
   - Push this repo to GitHub (already done if you're reading this from the repo).
   - On [render.com](https://render.com), "New +" → "Blueprint", point it at this repo. It picks up `render.yaml`, which builds and starts `web/` for you.
   - Once deployed, note the server's URL, e.g. `https://citadels-night-server.onrender.com`. Its WebSocket endpoint is that URL with `wss://` and `/ws`: `wss://citadels-night-server.onrender.com/ws`.
   - Free-tier services sleep after inactivity and take ~30-60s to wake on the next connection — the page will just sit at "Raising the gates…" a little longer on a cold start.

**2. Point the page at it.** Edit the one line near the top of `web/public/index.html`:
   ```js
   window.CITADELS_SERVER_URL = "wss://citadels-night-server.onrender.com/ws";
   ```
   Commit and push that change.

**3. Deploy the page to GitHub Pages.** This needs a workflow file that publishes `web/public` on every push to `main`. Add it once via GitHub's web UI (editing/creating files there doesn't need the `workflow` token scope a `git push` does): in your repo, go to **Add file → Create new file**, name it `.github/workflows/deploy-pages.yml`, and paste:
   ```yaml
   name: Deploy GitHub Pages

   on:
     push:
       branches: [main]
       paths:
         - "web/public/**"
         - ".github/workflows/deploy-pages.yml"
     workflow_dispatch:

   permissions:
     contents: read
     pages: write
     id-token: write

   concurrency:
     group: pages
     cancel-in-progress: true

   jobs:
     deploy:
       environment:
         name: github-pages
         url: ${{ steps.deployment.outputs.page_url }}
       runs-on: ubuntu-latest
       steps:
         - uses: actions/checkout@v4
         - uses: actions/configure-pages@v5
         - uses: actions/upload-pages-artifact@v3
           with:
             path: web/public
         - uses: actions/deploy-pages@v4
           id: deployment
   ```
   Commit it directly from that same page. Then, one-time setup: in the repo's Settings → Pages, set **Source** to **GitHub Actions**. The page goes live at `https://<your-username>.github.io/<repo-name>/` after the workflow runs.

Everyone, including the host, just opens that `github.io` link — no LAN needed anymore.
