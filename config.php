<?php
date_default_timezone_set('Asia/Manila');
const DEVICE_KEY = '4e4-sensitizer';       // same value goes in the ESP-01 code
const ADMIN_PASS = '4e4-sensitizer';     // dashboard login

function db() {
  static $pdo = null;
  if (!$pdo) {
    $pdo = new PDO('mysql:host=127.0.0.1;dbname=sensitizer;charset=utf8mb4', 'root', '', [
      PDO::ATTR_ERRMODE => PDO::ERRMODE_EXCEPTION,
      PDO::ATTR_DEFAULT_FETCH_MODE => PDO::FETCH_ASSOC,
    ]);
  }
  return $pdo;
}
function start_session() {
  session_set_cookie_params(['httponly' => true, 'samesite' => 'Lax']);
  session_start();
}
function need_login() {
  start_session();
  if (empty($_SESSION['ok'])) {
    http_response_code(401);
    header('Content-Type: application/json');
    echo '{"error":"login"}';
    exit;
  }
}