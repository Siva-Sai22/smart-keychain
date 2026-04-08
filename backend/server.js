const express = require("express");
const cors = require("cors");
const path = require("path");
const sqlite3 = require("sqlite3").verbose();
const app = express();

const dbPath = path.join(__dirname, "events.db");
const db = new sqlite3.Database(dbPath);

app.use(express.json());
app.use(cors());

db.serialize(() => {
  db.run(`
    CREATE TABLE IF NOT EXISTS events (
      id INTEGER PRIMARY KEY AUTOINCREMENT,
      lat REAL,
      lon REAL,
      speed REAL,
      accel REAL,
      event TEXT,
      time TEXT DEFAULT CURRENT_TIMESTAMP
    )
  `);
});

// API endpoint
app.post("/data", (req, res) => {
  const { lat, lon, speed, accel, event } = req.body;

  const sql = `
    INSERT INTO events (lat, lon, speed, accel, event)
    VALUES (?, ?, ?, ?, ?)
  `;

  db.run(sql, [lat, lon, speed, accel, event], function insertCallback(err) {
    if (err) {
      console.error("DB insert error:", err.message);
      return res.status(500).json({ status: "error", message: "Failed to store data" });
    }

    res.json({ status: "ok", id: this.lastID });
  });
});

// Get all events (for frontend)
app.get("/events", (req, res) => {
  db.all("SELECT * FROM events ORDER BY id DESC", [], (err, rows) => {
    if (err) {
      console.error("DB read error:", err.message);
      return res.status(500).json({ status: "error", message: "Failed to fetch events" });
    }

    res.json(rows);
  });
});

app.listen(3000, "0.0.0.0", () => {
  console.log("🚀 Server running on http://0.0.0.0:3000");
  console.log("📡 Ready to receive data from the ESP32...");
});
