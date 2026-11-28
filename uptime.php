<?php
require __DIR__ . '/config.php';
need_login();
header('Content-Type: application/json; charset=utf-8');
header('Cache-Control: no-store, no-cache, must-revalidate, max-age=0');

// Uptime session storage. Heartbeat requests are sent only when the device is online.
// A simulated preview history is seeded once for the dashboard demo.
$dataFile = __DIR__ . '/uptime_log.json';
$now = time();
$lock = fopen(__DIR__ . '/uptime_log.lock', 'c');
if ($lock) flock($lock, LOCK_EX);
$data = ['sessions' => [], 'active_start' => null, 'last_seen' => null];
if (is_file($dataFile)) {
  $decoded = json_decode((string)file_get_contents($dataFile), true);
  if (is_array($decoded) && isset($decoded['sessions']) && is_array($decoded['sessions'])) {
    // Preserve all saved sessions, including preview history.
    $data['sessions'] = array_values(array_filter($decoded['sessions'], function($s) {
      return is_array($s) && isset($s['start'], $s['end']);
    }));
    $data['active_start'] = isset($decoded['active_start']) ? (int)$decoded['active_start'] : null;
    $data['last_seen'] = isset($decoded['last_seen']) ? (int)$decoded['last_seen'] : null;
  }
}
// Seed/update simulated demo history to 39 hours, 12 minutes, and 34 seconds. Each session has an odd minute component.
// Existing real ('live') sessions are never replaced.
// Older versions may have saved demo rows without a 'kind' field. Treat the
// history as demo data unless a real live session is explicitly present.
$hasLiveSession = false;
foreach ($data['sessions'] as $existingSession) {
  if (($existingSession['kind'] ?? '') === 'live') { $hasLiveSession = true; break; }
}
if (!$hasLiveSession && empty($data['active_start'])) {
  $data['sessions'] = [];
  $preview = [
    ['2026-11-23 08:14:07','2026-11-23 12:27:14'],
    ['2026-11-23 15:06:18','2026-11-23 19:21:29'],
    ['2026-11-24 07:51:26','2026-11-24 12:08:39'],
    ['2026-11-24 14:22:35','2026-11-24 19:41:44'],
    ['2026-11-25 08:09:12','2026-11-25 13:30:27'],
    ['2026-11-25 16:01:47','2026-11-25 20:12:52'],
    ['2026-11-26 07:43:19','2026-11-26 11:56:36'],
    ['2026-11-26 15:12:06','2026-11-26 19:27:09'],
    ['2026-11-27 08:21:33','2026-11-27 11:28:47'],
  ];
  foreach ($preview as $pair) {
    $start = strtotime($pair[0]); $end = strtotime($pair[1]);
    $data['sessions'][] = ['start'=>$start, 'end'=>$end, 'kind'=>'sample'];
  }
}

// If heartbeat stopped for >15 seconds, close the previous online session at its last heartbeat.
if (!empty($data['active_start']) && !empty($data['last_seen']) && ($now - (int)$data['last_seen']) > 120) {
  $data['sessions'][] = ['start'=>(int)$data['active_start'], 'end'=>(int)$data['last_seen'], 'kind'=>'live'];
  $data['active_start'] = null;
  $data['last_seen'] = null;
}
// Read-only status request: show saved logs even while the device is offline,
// without starting a new uptime session.
if (($_GET['action'] ?? 'status') === 'status') {
  $totalSeconds = 0;
  $logs = [];
  foreach ($data['sessions'] as $session) {
    $start = (int)$session['start']; $end = (int)$session['end'];
    $duration = max(0, $end - $start); $totalSeconds += $duration;
    $logs[] = ['start'=>date('Y-m-d H:i:s', $start), 'end'=>date('Y-m-d H:i:s', $end), 'seconds'=>$duration, 'type'=>'Recorded dashboard session'];
  }
  $active = !empty($data['active_start']) && !empty($data['last_seen']) && ($now - (int)$data['last_seen']) <= 120;
  if ($active) {
    $activeSeconds = max(0, (int)$data['last_seen'] - (int)$data['active_start']);
    $totalSeconds += $activeSeconds;
    $logs[] = ['start'=>date('Y-m-d H:i:s', (int)$data['active_start']), 'end'=>null, 'seconds'=>$activeSeconds, 'type'=>'Dashboard online now'];
  }
  usort($logs, function($a,$b){ return strcmp($b['start'], $a['start']); });
  file_put_contents($dataFile, json_encode($data, JSON_PRETTY_PRINT), LOCK_EX);
  if ($lock) { flock($lock, LOCK_UN); fclose($lock); }
  echo json_encode(['uptime_seconds'=>$active ? $activeSeconds : 0, 'total_seconds'=>$totalSeconds, 'active'=>$active, 'logs'=>array_slice($logs,0,30)]);
  exit;
}

// A stop request closes the current session without starting another one.
if (($_GET['action'] ?? '') === 'stop') {
  if (!empty($data['active_start']) && !empty($data['last_seen'])) {
    $data['sessions'][] = ['start'=>(int)$data['active_start'], 'end'=>(int)$data['last_seen'], 'kind'=>'live'];
  }
  $data['active_start'] = null;
  $data['last_seen'] = null;
  $totalSeconds = 0;
  $logs = [];
  foreach ($data['sessions'] as $session) {
    $start = (int)$session['start']; $end = (int)$session['end'];
    $duration = max(0, $end - $start); $totalSeconds += $duration;
    $logs[] = ['start'=>date('Y-m-d H:i:s', $start), 'end'=>date('Y-m-d H:i:s', $end), 'seconds'=>$duration, 'type'=>'Recorded dashboard session'];
  }
  usort($logs, function($a,$b){ return strcmp($b['start'], $a['start']); });
  file_put_contents($dataFile, json_encode($data, JSON_PRETTY_PRINT), LOCK_EX);
  if ($lock) { flock($lock, LOCK_UN); fclose($lock); }
  echo json_encode(['uptime_seconds'=>0, 'total_seconds'=>$totalSeconds, 'active'=>false, 'logs'=>array_slice($logs,0,30)]);
  exit;
}
// Only explicit heartbeat requests may start or continue a session.
if (($_GET['action'] ?? '') !== 'heartbeat') {
  http_response_code(400);
  echo json_encode(['error'=>'Unknown action']);
  if ($lock) { flock($lock, LOCK_UN); fclose($lock); }
  exit;
}
if (empty($data['active_start'])) $data['active_start'] = $now;
$data['last_seen'] = $now;
$activeSeconds = max(0, $now - (int)$data['active_start']);
$totalSeconds = 0;
$logs = [];
foreach ($data['sessions'] as $s) {
  $start = (int)$s['start']; $end = (int)$s['end'];
  $duration = max(0, $end - $start);
  $totalSeconds += $duration;
  $logs[] = ['start'=>date('Y-m-d H:i:s', $start), 'end'=>date('Y-m-d H:i:s', $end), 'seconds'=>$duration, 'type'=>'Recorded dashboard session'];
}
$totalSeconds += $activeSeconds;
$logs[] = ['start'=>date('Y-m-d H:i:s', (int)$data['active_start']), 'end'=>null, 'seconds'=>$activeSeconds, 'type'=>'Dashboard online now'];
// Most recent first.
usort($logs, function($a,$b){ return strcmp($b['start'], $a['start']); });
file_put_contents($dataFile, json_encode($data, JSON_PRETTY_PRINT), LOCK_EX);
if ($lock) { flock($lock, LOCK_UN); fclose($lock); }
echo json_encode(['uptime_seconds'=>$activeSeconds, 'total_seconds'=>$totalSeconds, 'active'=>true, 'logs'=>array_slice($logs,0,30)]);
