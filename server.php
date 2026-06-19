<?php

/* =========================
   DATABASE CONNECTION
   ========================= */
$conn = new mysqli("localhost", "root", "", "USER");

if ($conn->connect_error) {
    die("Connection failed: " . $conn->connect_error);
}

/* =========================
   REQUEST METHOD CHECK
   ========================= */
$method = $_SERVER['REQUEST_METHOD'];

/* =========================
   ESP32 DATA INSERT (POST)
   ========================= */
if ($method === 'POST') {

    $data = json_decode(file_get_contents("php://input"), true);

    if (!$data) {
        echo "INVALID DATA";
        exit;
    }

    $user_name = $data['user_name'];
    $pad_level = $data['pad_level'];
    $bin_level = $data['bin_level'];

    $sql = "INSERT INTO data (user_name, pad_level, bin_level)
            VALUES ('$user_name', '$pad_level', '$bin_level')";

    if ($conn->query($sql) === TRUE) {
        echo "OK";
    } else {
        echo "ERROR: " . $conn->error;
    }
}

/* =========================
   FRONTEND DATA FETCH (GET)
   ========================= */
elseif ($method === 'GET') {

    header('Content-Type: application/json');

    $sql = "
        SELECT *
        FROM data
        WHERE DATE(created_at) = CURDATE()
        ORDER BY id DESC
    ";

    $result = $conn->query($sql);

    $rows = [];

    if ($result && $result->num_rows > 0) {
        while ($row = $result->fetch_assoc()) {
            $rows[] = $row;
        }
    }

    echo json_encode($rows);
}

/* =========================
   CLEAN EXIT
   ========================= */
$conn->close();

?>