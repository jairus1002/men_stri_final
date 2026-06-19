<?php

header('Content-Type: application/json');

// DB connection
$conn = new mysqli("localhost", "root", "", "USER");

if ($conn->connect_error) {
    die(json_encode(["error" => "DB connection failed"]));
}

// ONLY FETCH HISTORY DATA (NO PAD / BIN)
$sql = "
    SELECT user_name, created_at
    FROM data
    WHERE user_name IS NOT NULL
      AND user_name != ''
    ORDER BY created_at DESC
";

$result = $conn->query($sql);

$rows = [];

if ($result) {
    while ($row = $result->fetch_assoc()) {
        $rows[] = $row;
    }
}

echo json_encode($rows);

$conn->close();
?>