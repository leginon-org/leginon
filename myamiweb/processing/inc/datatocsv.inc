<?php
# wjr replace sprintf commands with php built-in functions
# taken from
# https://stackoverflow.com/questions/16251625/how-to-create-and-download-a-csv-file-from-php-script
function array_to_csv_download($array, $filename = "export.csv", $delimiter=",") {
    header('Content-Type: application/csv');
    header('Content-Disposition: attachment; filename="'.$filename.'";');

    // open the "output" stream
    // see http://www.php.net/manual/en/wrappers.php.php#refsect2-wrappers.php-unknown-unknown-unknown-descriptioq
    $f = fopen('php://output', 'w');

    foreach ($array as $line) {
        // pass the default enclosure/escape explicitly (omitting $escape is deprecated in PHP 8.4+)
        fputcsv($f, $line, $delimiter, '"', '\\');
    }
}   

?>
