<?php
require __DIR__ . '/config.php';
if (!hash_equals(DEVICE_KEY, $_SERVER['HTTP_X_DEVICE_KEY'] ?? '')) { http_response_code(403); exit('NO'); }
$dev  = preg_replace('/[^A-Za-z0-9_-]/', '', $_SERVER['HTTP_X_DEVICE_ID'] ?? 'sensitizer-1');
$body = file_get_contents('php://input');
if (strlen($body) > 2000) { http_response_code(413); exit('BIG'); }
$pdo = db();

$pdo->prepare("INSERT INTO device_state (device,last_seen) VALUES (?,NOW())
               ON DUPLICATE KEY UPDATE last_seen=NOW()")->execute([$dev]);

// The ESP appends its last (possibly OLD) status line AFTER the event lines. Handle status/log lines
// first and event lines last, so an old "S,A,..." line can never overwrite the mode that
// E,MODE / E,SLEEP / E,WAKE just set (this is what kept the dashboard from showing Sleep).
$stat = []; $evt = [];
foreach (preg_split('/\r?\n/', trim($body)) as $l) {
  if (isset($l[0]) && $l[0] === 'E') $evt[] = $l; else $stat[] = $l;
}
foreach (array_merge($stat, $evt) as $line) {
  $f = explode(',', trim($line));
  $t = $f[0];
  if (($t === 'S' || $t === 'L') && count($f) === 10) {
    $mode = in_array($f[1], ['A','M','S'], true) ? $f[1] : 'A';
    $v = [$mode, (int)$f[2], (int)$f[3], (float)$f[4], (int)$f[5],
          (int)$f[6], (int)$f[7], (int)$f[8], (int)$f[9]];
    if ($t === 'S') {
      $pdo->prepare("UPDATE device_state SET mode=?,distance_mm=?,hand=?,weight_g=?,supply_pct=?,
                     spill_lower=?,spill_upper=?,pump=?,buzzer=?,last_status=NOW() WHERE device=?")
          ->execute([...$v, $dev]);
    } else {
      $pdo->prepare("INSERT INTO readings (device,mode,distance_mm,hand,weight_g,supply_pct,
                     spill_lower,spill_upper,pump,buzzer) VALUES (?,?,?,?,?,?,?,?,?,?)")
          ->execute([$dev, ...$v]);
    }
  } elseif ($t === 'E' && count($f) >= 3) {
    $name = substr(preg_replace('/[^A-Z_]/', '', $f[1]), 0, 24);
    $val  = substr(preg_replace('/[^A-Za-z0-9.\-]/', '', $f[2]), 0, 16);
    $pdo->prepare("INSERT INTO events (device,name,value) VALUES (?,?,?)")->execute([$dev, $name, $val]);
    if ($name === 'MODE' && in_array($val, ['A','M','S'], true))
      $pdo->prepare("UPDATE device_state SET mode_changed_at=IF(mode<=>?,mode_changed_at,NOW()), mode=? WHERE device=?")
          ->execute([$val, $val, $dev]);
    if ($name === 'BOOT')
      $pdo->prepare("UPDATE sleep_log SET wake_at=NOW(), duration_s=TIMESTAMPDIFF(SECOND,sleep_at,NOW())
                     WHERE device=? AND wake_at IS NULL")->execute([$dev]);
    if ($name === 'SLEEP') {
      $pdo->prepare("UPDATE device_state SET mode_changed_at=IF(mode<=>'S',mode_changed_at,NOW()), mode='S' WHERE device=?")
          ->execute([$dev]);
      $open = $pdo->prepare("SELECT id FROM sleep_log WHERE device=? AND wake_at IS NULL LIMIT 1");
      $open->execute([$dev]);
      if (!$open->fetch())
        $pdo->prepare("INSERT INTO sleep_log (device,sleep_at) VALUES (?,NOW())")->execute([$dev]);
    }
    if ($name === 'WAKE')
      $pdo->prepare("UPDATE sleep_log SET wake_at=NOW(), duration_s=TIMESTAMPDIFF(SECOND,sleep_at,NOW())
                     WHERE device=? AND wake_at IS NULL")->execute([$dev]);
  }
}

// reply: oldest pending command (max 60 s old) or OK
$st = $pdo->prepare("SELECT id,cmd FROM commands WHERE device=? AND delivered_at IS NULL
                     AND created_at > NOW() - INTERVAL 60 SECOND ORDER BY id LIMIT 1");
$st->execute([$dev]);
$c = $st->fetch();
header('Content-Type: text/plain');
if ($c) {
  $pdo->prepare("UPDATE commands SET delivered_at=NOW() WHERE id=?")->execute([$c['id']]);
  echo $c['cmd'];
} else {
  echo 'OK';
}