<?php
require __DIR__ . '/config.php';
need_login();
header('Content-Type: application/json');
if ($_SERVER['REQUEST_METHOD'] !== 'POST' || ($_SERVER['HTTP_X_REQUESTED_WITH'] ?? '') !== 'fetch') {
  http_response_code(400); exit('{"error":"bad"}');
}
$allowed = ['CMD,MODE,AUTO','CMD,MODE,MAINT','CMD,SLEEP','CMD,WAKE',
            'CMD,PUMP,ON','CMD,PUMP,OFF','CMD,BUZZ,ON','CMD,BUZZ,OFF','CMD,READ'];
$cmd = (string)($_POST['cmd'] ?? '');
if (!in_array($cmd, $allowed, true)) { http_response_code(400); exit('{"error":"bad"}'); }
db()->prepare("INSERT INTO commands (device,cmd) VALUES ('sensitizer-1',?)")->execute([$cmd]);
echo '{"ok":true}';