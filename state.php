<?php
require __DIR__ . '/config.php';
need_login();
header('Content-Type: application/json');
$dev = 'sensitizer-1';
$pdo = db();

$st = $pdo->prepare("SELECT *, TIMESTAMPDIFF(SECOND,last_seen,NOW()) AS age FROM device_state WHERE device=?");
$st->execute([$dev]);
$state = $st->fetch() ?: null;

$ev = $pdo->prepare("SELECT created_at,name,value FROM events WHERE device=? ORDER BY id DESC LIMIT 20");
$ev->execute([$dev]);

$rd = $pdo->prepare("SELECT created_at,mode,distance_mm,weight_g,supply_pct,spill_lower,spill_upper
                     FROM readings WHERE device=? ORDER BY id DESC LIMIT 30");
$rd->execute([$dev]);

$sl = $pdo->prepare("SELECT sleep_at,wake_at,duration_s FROM sleep_log WHERE device=? ORDER BY id DESC LIMIT 20");
$sl->execute([$dev]);

echo json_encode(['state' => $state, 'events' => $ev->fetchAll(), 'readings' => $rd->fetchAll(), 'sleep' => $sl->fetchAll()]);