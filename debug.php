<?php
// TEMPORARY diagnostic page. Log in to the dashboard first, then open /sensitizer/debug.php. Delete it when done.
require __DIR__ . '/config.php';
need_login();
header('Content-Type: text/plain; charset=utf-8');
try {
  $pdo = db();
  echo "Server time now: ", $pdo->query("SELECT NOW()")->fetchColumn(), "\n\n";
  echo "== device_state ==\n";
  print_r($pdo->query("SELECT device,mode,last_seen,last_status,mode_changed_at FROM device_state")->fetchAll());
  echo "\n== last 10 commands (newest first) ==\n";
  echo "delivered_at EMPTY = the ESP has not picked it up\n";
  print_r($pdo->query("SELECT id,device,cmd,created_at,delivered_at FROM commands ORDER BY id DESC LIMIT 10")->fetchAll());
  echo "\n== last 12 events ==\n";
  print_r($pdo->query("SELECT created_at,name,value FROM events ORDER BY id DESC LIMIT 12")->fetchAll());
} catch (Throwable $e) {
  echo "ERROR: ", $e->getMessage(), "\n";
}
