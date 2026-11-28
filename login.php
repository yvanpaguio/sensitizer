<?php
require __DIR__ . '/config.php';
start_session();
header('Content-Type: application/json');
if (hash_equals(ADMIN_PASS, (string)($_POST['password'] ?? ''))) {
  session_regenerate_id(true);
  $_SESSION['ok'] = true;
  echo '{"ok":true}';
} else {
  sleep(1);
  http_response_code(401);
  echo '{"error":"bad"}';
}