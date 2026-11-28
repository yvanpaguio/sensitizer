<?php
require __DIR__ . '/config.php';
start_session();
$_SESSION = [];
session_destroy();
header('Content-Type: application/json');
echo '{"ok":true}';