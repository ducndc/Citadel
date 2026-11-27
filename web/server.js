"use strict";

// Local/LAN server for Citadels Night, standing in for the Claude Artifact
// `db`/`user` capabilities the page was originally built against (see
// public/shim.js for the client-side half of this). Whoever runs this,
// including the host, opens http://<this machine's address>:<port>/ in a
// browser to play - the same "the server never plays, every seat including
// the host's own connects as a client" shape as the project's C++ LAN mode,
// for the same reason: it keeps "who's a player" uniform instead of special-
// casing the host.
//
// Trust model: this is a plain local WebSocket relay with no per-client
// access control - any connected client could, if it went looking, ask for
// another player's hand or secret character over the same socket. The
// claude.ai-hosted version at least enforces real privacy on secret
// characters (the data/users/ prefix); this one doesn't, for anything. Same
// "play among friends, not strangers" caveat as the rest of this project,
// just a notch more honest-system here specifically. Fine for a LAN game
// night; don't expose this server to the open internet.

var http = require("http");
var fs = require("fs");
var path = require("path");
var WebSocket = require("ws");
var SharedStore = require("./store").SharedStore;

var PUBLIC_DIR = path.join(__dirname, "public");
var MIME = { ".html": "text/html; charset=utf-8", ".js": "application/javascript; charset=utf-8" };

var store = new SharedStore();
var directory = Object.create(null); // id -> name, for the profiles() lookup

function send(ws, obj) {
  if (ws.readyState === WebSocket.OPEN) ws.send(JSON.stringify(obj));
}

var httpServer = http.createServer(function (req, res) {
  var urlPath = req.url === "/" ? "/index.html" : req.url;
  var filePath = path.normalize(path.join(PUBLIC_DIR, urlPath));
  if (filePath.indexOf(PUBLIC_DIR) !== 0) {
    res.writeHead(403);
    res.end("Forbidden");
    return;
  }
  fs.readFile(filePath, function (err, data) {
    if (err) {
      res.writeHead(404);
      res.end("Not found");
      return;
    }
    var ext = path.extname(filePath);
    res.writeHead(200, { "Content-Type": MIME[ext] || "application/octet-stream" });
    res.end(data);
  });
});

var wss = new WebSocket.Server({ server: httpServer, path: "/ws" });

wss.on("connection", function (ws) {
  var subs = new Map(); // subId -> unsubscribe fn

  ws.on("message", function (raw) {
    var msg;
    try { msg = JSON.parse(raw); } catch (e) { return; }

    switch (msg.type) {
      case "identify":
        directory[msg.id] = { name: msg.name };
        return;

      case "profiles": {
        var result = {};
        (msg.ids || []).forEach(function (id) { result[id] = directory[id] ? directory[id].name : ""; });
        send(ws, { type: "result", reqId: msg.reqId, profiles: result });
        return;
      }

      case "get":
        store.get(msg.path).then(function (snap) {
          send(ws, { type: "result", reqId: msg.reqId, exists: snap.exists, data: snap.data });
        });
        return;

      case "set":
        store.set(msg.path, msg.data)
          .then(function () { send(ws, { type: "result", reqId: msg.reqId, ok: true }); })
          .catch(function (e) { send(ws, { type: "result", reqId: msg.reqId, error: e.message }); });
        return;

      case "update":
        store.update(msg.path, msg.data)
          .then(function () { send(ws, { type: "result", reqId: msg.reqId, ok: true }); })
          .catch(function (e) { send(ws, { type: "result", reqId: msg.reqId, error: e.message }); });
        return;

      case "delete":
        store.delete(msg.path).then(function () { send(ws, { type: "result", reqId: msg.reqId, ok: true }); });
        return;

      case "acquire":
        store.acquire(msg.path, msg.opts || {}).then(function (res) {
          send(ws, Object.assign({ type: "result", reqId: msg.reqId }, res));
        });
        return;

      case "subscribe": {
        var unsub = store.onSnapshot(msg.path, function (snap) {
          send(ws, { type: "snapshot", subId: msg.subId, exists: snap.exists, data: snap.data });
        });
        subs.set(msg.subId, unsub);
        return;
      }

      case "unsubscribe": {
        var fn = subs.get(msg.subId);
        if (fn) { fn(); subs.delete(msg.subId); }
        return;
      }
    }
  });

  ws.on("close", function () {
    subs.forEach(function (unsub) { unsub(); });
    subs.clear();
  });
});

var port = parseInt(process.argv[2], 10) || parseInt(process.env.PORT, 10) || 8080;
httpServer.listen(port, function () {
  console.log("Citadels Night (local) is running.");
  console.log("  On this machine:  http://localhost:" + port + "/");
  console.log("  On your LAN:      http://<this machine's IP>:" + port + "/");
  console.log("Everyone, including you, opens one of those URLs in a browser to play.");
});
