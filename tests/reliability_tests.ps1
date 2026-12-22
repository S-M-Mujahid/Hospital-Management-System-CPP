param(
    [Parameter(Mandatory = $true)][string]$Executable,
    [Parameter(Mandatory = $true)][string]$ProjectRoot
)

$ErrorActionPreference = 'Stop'
$Executable = (Resolve-Path -LiteralPath $Executable).Path
$ProjectRoot = (Resolve-Path -LiteralPath $ProjectRoot).Path
$suiteRoot = Join-Path $env:TEMP ('hospital-reliability-' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $suiteRoot | Out-Null
$passed = 0

function Assert-Contains([string]$Text, [string]$Expected, [string]$Case) {
    if (-not $Text.Contains($Expected)) { throw "$Case failed: missing output '$Expected'.`n$Text" }
}

function Invoke-Hospital([string]$Name, [string[]]$Lines, [bool]$Seed = $true) {
    $work = Join-Path $suiteRoot $Name
    $data = Join-Path $work 'data'
    New-Item -ItemType Directory -Force -Path $data | Out-Null
    if ($Seed) { Copy-Item -Path (Join-Path $ProjectRoot 'data\*.csv') -Destination $data }
    [System.IO.File]::WriteAllLines((Join-Path $work 'input.txt'), $Lines, [System.Text.UTF8Encoding]::new($false))
    Push-Location $work
    $previousPreference = $ErrorActionPreference
    $ErrorActionPreference = 'Continue'
    try {
        $output = @(Get-Content -LiteralPath (Join-Path $work 'input.txt') | & $Executable 2>&1)
        $code = $LASTEXITCODE
    } finally { Pop-Location; $ErrorActionPreference = $previousPreference }
    if ($code -ne 0) { throw "$Name exited with code $code.`n$($output -join "`n")" }
    return [pscustomobject]@{ Directory = $work; Output = ($output -join "`n") }
}

function Invoke-PatientTreeCase([string]$Name, [int[]]$Ids) {
    $work = Join-Path $suiteRoot $Name
    $data = Join-Path $work 'data'
    New-Item -ItemType Directory -Force -Path $data | Out-Null
    $rows = for ($i=0; $i -lt $Ids.Count; ++$i) { "$($Ids[$i]),TreePatient$i,30,Checkup,000-000-0001" }
    [System.IO.File]::WriteAllLines((Join-Path $data 'patients.csv'), $rows, [System.Text.UTF8Encoding]::new($false))
    foreach ($file in @('doctors.csv','appointments.csv','history.csv')) { [System.IO.File]::WriteAllText((Join-Path $data $file), '') }
    [System.IO.File]::WriteAllLines((Join-Path $work 'input.txt'), @('admin','admin123','1','3',[string]$Ids[1],'0','0'))
    Push-Location $work
    $previousPreference = $ErrorActionPreference
    $ErrorActionPreference = 'Continue'
    try { $output = @(Get-Content input.txt | & $Executable 2>&1); $code = $LASTEXITCODE } finally { Pop-Location; $ErrorActionPreference = $previousPreference }
    if ($code -ne 0) { throw "$Name tree case exited with code $code.`n$($output -join "`n")" }
    return ($output -join "`n")
}

try {
    $sampleLines = @(
        'admin','admin123',
        '1','3','1','4','999999','5','999999','5','1','6','1','6','2','6','3','6','4','0',
        '2','2','6','5','1','0',
        '3','6','3','4','5','999999','5','1','5','2','8','6','6','0',
        '4','2','1','0',
        '5','2','0','7','0','0'
    )
    $sample = Invoke-Hospital 'sample-workflows' $sampleLines
    foreach ($value in @('Patient 1 | Amina Rahman | Hypertension','BST: found; AVL: found; hash index: found; binary search: found','Patient not found.','Patient has linked appointments or medical history and cannot be deleted.','Dr. Nadia Hussain','On duty: Dr. 1','Queue empty.','Waiting patients: 1 -> 2','Serving patient 1.','Serving patient 2.','No emergency patients.','Nothing to undo.','Sorted using selected algorithm.')) { Assert-Contains $sample.Output $value 'sample workflow' }
    Assert-Contains $sample.Output 'Patient has linked appointments or medical history and cannot be deleted.' 'linked patient deletion guard'
    Assert-Contains $sample.Output 'Doctor has linked appointments and cannot be deleted.' 'linked doctor deletion guard'
    $passed++

    $validAppointment = Invoke-Hospital 'valid-appointment' @('admin','admin123','3','1','1','1','2028-02-29','Valid leap date','2','0','0')
    Assert-Contains $validAppointment.Output 'Appointment booked.' 'valid appointment booking'
    Assert-Contains $validAppointment.Output '2028-02-29,Valid leap date' 'appointment persistence'
    $passed++

    $invalidDate = Invoke-Hospital 'invalid-date' @('admin','admin123','3','1','1','1','2026-02-30','Invalid date','0','0')
    Assert-Contains $invalidDate.Output 'Use a real date in YYYY-MM-DD format' 'appointment date validation'
    if ((Get-Content (Join-Path $invalidDate.Directory 'data\appointments.csv')).Count -ne 5) { throw 'Invalid appointment date was persisted.' }
    $passed++

    $historyAdd = Invoke-Hospital 'history-add' @('admin','admin123','4','1','1','2026-02-30','Invalid note date','1','1','2026-12-20','Valid note','0','0')
    Assert-Contains $historyAdd.Output 'Use a real date in YYYY-MM-DD format' 'history date validation'
    if ((Get-Content (Join-Path $historyAdd.Directory 'data\history.csv')).Count -ne 6) { throw 'History add did not append exactly one valid row.' }
    Assert-Contains (Get-Content (Join-Path $historyAdd.Directory 'data\history.csv') -Raw) '2026-12-20,Valid note' 'history persistence'
    $passed++

    $historyList = Invoke-Hospital 'history-linked-list-operations' @('admin','admin123','4','1','1','2027-01-01','First new note','1','1','2027-01-02','Second new note','7','1','2027-01-03','Last appended note','2','1','6','1','3','1','4','1','5','1','2027-01-01','4','1','2','1','0','0')
    Assert-Contains $historyList.Output 'First new note' 'history forward traversal'
    Assert-Contains $historyList.Output 'Second new note' 'history reverse traversal'
    Assert-Contains $historyList.Output 'Last appended note' 'history tail insertion'
    Assert-Contains $historyList.Output 'History entry deleted.' 'history head/tail/specific deletion'
    Assert-Contains $historyList.Output 'No history found.' 'empty patient history after deletion'
    if ((Get-Content (Join-Path $historyList.Directory 'data\history.csv')).Count -ne 4) { throw 'History linked-list insertion/deletion did not persist the expected records.' }
    $passed++

    $singleDir = Join-Path $suiteRoot 'single-record-delete'
    $singleData = Join-Path $singleDir 'data'
    New-Item -ItemType Directory -Force -Path $singleData | Out-Null
    [System.IO.File]::WriteAllText((Join-Path $singleData 'patients.csv'), "1,Single Patient,30,Checkup,000-000-0001`n")
    foreach ($file in @('doctors.csv','appointments.csv','history.csv')) { [System.IO.File]::WriteAllText((Join-Path $singleData $file), '') }
    [System.IO.File]::WriteAllLines((Join-Path $singleDir 'input.txt'), @('admin','admin123','1','5','1','3','1','0','0'))
    Push-Location $singleDir
    try { $singleOutput = @(Get-Content input.txt | & $Executable 2>&1); $singleExit = $LASTEXITCODE } finally { Pop-Location }
    if ($singleExit -ne 0) { throw 'Single-patient deletion case crashed.' }
    $singleText = $singleOutput -join "`n"
    Assert-Contains $singleText 'Patient deleted.' 'unlinked patient deletion'
    Assert-Contains $singleText 'Patient not found (BST not found, AVL not found, hash not found, binary search not found).' 'tree indexes after delete'
    if ((Get-Item (Join-Path $singleData 'patients.csv')).Length -ne 0) { throw 'Deleted patient remained in CSV.' }
    $passed++

    $positionCase = Invoke-Hospital 'patient-array-positions' @('admin','admin123','1','7','1','20','Zulu','Checkup','000-000-0001','7','2','25','Mike','Checkup','000-000-0002','7','3','2','30','Alpha','Cold','000-000-0003','2','5','1','5','2','2','0','0') $false
    Assert-Contains $positionCase.Output 'Patient inserted at position. ID 3.' 'patient insertion before reference'
    Assert-Contains $positionCase.Output '3 | Alpha | age 30' 'patient array head and tail deletion'
    if ((Get-Content (Join-Path $positionCase.Directory 'data\patients.csv')).Count -ne 1) { throw 'Patient positional insert/delete did not persist the expected remaining record.' }
    $passed++

    $invalidDoctor = Invoke-Hospital 'invalid-doctor-reference' @('admin','admin123','3','1','1','999999','0','0')
    Assert-Contains $invalidDoctor.Output 'Doctor not found.' 'invalid doctor reference'
    $passed++

    $appointmentDelete = Invoke-Hospital 'appointment-list-delete' @('admin','admin123','3','7','1','7','3','7','5','2','0','0')
    Assert-Contains $appointmentDelete.Output 'Appointment deleted.' 'doubly linked appointment head/middle/tail deletion'
    Assert-Contains $appointmentDelete.Output '2,2,2,2026-12-29,Diabetes management review' 'appointment forward traversal after deletion'
    if ((Get-Content (Join-Path $appointmentDelete.Directory 'data\appointments.csv')).Count -ne 2) { throw 'Appointment deletion did not persist the expected records.' }
    $passed++

    foreach ($rotationCase in @(
        @{ Name = 'avl-left-left'; Ids = @(30,20,10) },
        @{ Name = 'avl-right-right'; Ids = @(10,20,30) },
        @{ Name = 'avl-left-right'; Ids = @(30,10,20) },
        @{ Name = 'avl-right-left'; Ids = @(10,30,20) }
    )) {
        $treeOutput = Invoke-PatientTreeCase $rotationCase.Name $rotationCase.Ids
        Assert-Contains $treeOutput 'BST: found; AVL: found; hash index: found; binary search: found' $rotationCase.Name
        $passed++
    }

    $dutyDelete = Invoke-Hospital 'duty-single-delete' @('admin','admin123','2','1','Temporary Doctor','General','30','5','1','6','0','0','0') $false
    Assert-Contains $dutyDelete.Output 'Doctor deleted.' 'circular duty node deletion'
    Assert-Contains $dutyDelete.Output 'No doctor duty schedule is available.' 'empty circular duty list'
    $passed++

    $graph = Invoke-Hospital 'department-graph' @('admin','admin123','6','0','5','0') $false
    Assert-Contains $graph.Output 'BFS: Reception -> Emergency -> Pharmacy -> Cardiology -> Surgery -> Radiology -> end' 'department breadth-first traversal'
    Assert-Contains $graph.Output 'DFS: Reception -> Emergency -> Cardiology -> Surgery -> Radiology -> Pharmacy -> end' 'department depth-first traversal'
    Assert-Contains $graph.Output 'Prim total weight:' 'department spanning tree'
    $passed++

    $triage = Invoke-Hospital 'emergency-heap-workflow' @('admin','admin123','5','1','1','2','Minor','1','2','5','Critical','4','3','2','0','0')
    Assert-Contains $triage.Output 'Emergency heap order:' 'manual heap display'
    Assert-Contains $triage.Output 'Patient 2 severity 5 | Critical' 'highest-severity heap entry'
    Assert-Contains $triage.Output 'Patient 1 severity 2 | Minor' 'remaining heap entry after extraction'
    $passed++

    $maxIdDir = Join-Path $suiteRoot 'maximum-id'
    $maxIdData = Join-Path $maxIdDir 'data'
    New-Item -ItemType Directory -Force -Path $maxIdData | Out-Null
    [System.IO.File]::WriteAllText((Join-Path $maxIdData 'patients.csv'), "2147483647,Maximum ID,30,Checkup,000-000-0001`n")
    foreach ($file in @('doctors.csv','appointments.csv','history.csv')) { [System.IO.File]::WriteAllText((Join-Path $maxIdData $file), '') }
    [System.IO.File]::WriteAllLines((Join-Path $maxIdDir 'input.txt'), @('admin','admin123','1','1','0','0'))
    Push-Location $maxIdDir
    try { $maxIdOutput = @(Get-Content input.txt | & $Executable 2>&1); $maxIdExit = $LASTEXITCODE } finally { Pop-Location }
    if ($maxIdExit -ne 0) { throw 'Maximum ID case crashed.' }
    Assert-Contains ($maxIdOutput -join "`n") 'Patient ID space is exhausted.' 'maximum patient ID handling'
    if ((Get-Content (Join-Path $maxIdData 'patients.csv')).Count -ne 1) { throw 'Maximum ID case changed the original CSV.' }
    $passed++

    $textLimit = ('x' * 121) -join ''
    $undoView = Invoke-Hospital 'undo-stack-view' @('admin','admin123','1','1','22','Recent Patient','Flu','000-000-0010','0','8','0') $false
    Assert-Contains $undoView.Output 'Recent additions (latest first):' 'undo stack traversal'
    Assert-Contains $undoView.Output 'Patient ID 1' 'undo stack peek/display'
    $passed++

    $stackDir = Join-Path $suiteRoot 'undo-stack-capacity'
    $stackData = Join-Path $stackDir 'data'
    New-Item -ItemType Directory -Force -Path $stackData | Out-Null
    foreach ($file in @('patients.csv','doctors.csv','appointments.csv','history.csv')) { [System.IO.File]::WriteAllText((Join-Path $stackData $file), '') }
    $stackLines = [System.Collections.Generic.List[string]]::new()
    foreach ($value in @('admin','admin123','2')) { $stackLines.Add($value) }
    for ($i=0; $i -lt 1001; ++$i) { foreach ($value in @('1','Temporary Doctor','General','30','5','1')) { $stackLines.Add($value) } }
    $stackLines.Add('0'); $stackLines.Add('0')
    [System.IO.File]::WriteAllLines((Join-Path $stackDir 'input.txt'), $stackLines, [System.Text.UTF8Encoding]::new($false))
    Push-Location $stackDir
    $previousPreference = $ErrorActionPreference
    $ErrorActionPreference = 'Continue'
    try { $stackOutput = @(Get-Content input.txt | & $Executable 2>&1); $stackExit = $LASTEXITCODE } finally { Pop-Location; $ErrorActionPreference = $previousPreference }
    if ($stackExit -ne 0) { throw 'Undo stack capacity case crashed.' }
    Assert-Contains ($stackOutput -join "`n") 'Undo stack is full; this operation cannot be undone.' 'undo stack overflow'
    $passed++

    $textCase = Invoke-Hospital 'text-validation' @('admin','admin123','1','1','25',$textLimit,'Flu','000-000-0001','1','26','O''Neil-Clinic','Cold','000-000-0002','3','O''Neil','0','0') $false
    Assert-Contains $textCase.Output 'Text fields must be 1-120 characters' 'long text validation'
    Assert-Contains $textCase.Output 'Added patient ID 1.' 'apostrophe input'
    Assert-Contains (Get-Content (Join-Path $textCase.Directory 'data\patients.csv') -Raw) 'O''Neil-Clinic' 'special character persistence'
    $passed++

    $badLogin = Invoke-Hospital 'login-failures' @('wrong','bad','wrong','bad','wrong','bad') $false
    Assert-Contains $badLogin.Output 'Login failed. Goodbye.' 'login attempt limit'
    $eof = Invoke-Hospital 'input-eof' @() $false
    Assert-Contains $eof.Output 'Input closed. Exiting safely.' 'end-of-input handling'
    $passed += 2

    $invalidLines = @('admin','admin123','','letters','-7','999999999999999999999999','99','7','3','6','4','5','999999','0','0')
    $invalid = Invoke-Hospital 'invalid-input' $invalidLines
    Assert-Contains $invalid.Output 'Enter a whole number from' 'numeric validation'
    Assert-Contains $invalid.Output 'Nothing to undo.' 'stack underflow'
    Assert-Contains $invalid.Output 'Queue empty.' 'queue underflow'
    if ($invalid.Output -match 'DSA Lab Demonstrations') { throw 'Unexpected DSA lab menu found.' }
    $passed++

    $empty = Invoke-Hospital 'empty-data' @('admin','admin123','7','1','2','3','999','6','1','6','2','6','3','6','4','0','2','2','6','3','missing','0','3','2','3','4','6','0','4','2','1','0','5','2','0','0') $false
    Assert-Contains $empty.Output 'Nothing to undo.' 'empty stack'
    Assert-Contains $empty.Output 'No patients.' 'empty patient list'
    Assert-Contains $empty.Output 'No doctors.' 'empty doctor list'
    Assert-Contains $empty.Output 'No appointments.' 'empty appointment list'
    Assert-Contains $empty.Output 'No doctor duty schedule is available.' 'empty duty list'
    Assert-Contains $empty.Output 'No emergency patients.' 'empty priority queue'
    foreach ($file in @('patients.csv','doctors.csv','appointments.csv')) { if (-not (Test-Path (Join-Path $empty.Directory "data\$file"))) { throw "Missing CSV was not safely created: $file" } }
    $passed++

    $malformedDir = Join-Path $suiteRoot 'malformed-data'
    $malformedData = Join-Path $malformedDir 'data'
    New-Item -ItemType Directory -Force -Path $malformedData | Out-Null
    $patientsRaw = "1,Valid Person,30,Checkup,000-000-0001`n1,Duplicate ID,31,Cold,000-000-0002`n2x,Bad numeric,40,Flu,000-000-0003`n3,Missing fields`n4,Comma,Name,50,Cold,000-000-0004`n"
    [System.IO.File]::WriteAllText((Join-Path $malformedData 'patients.csv'), $patientsRaw)
    [System.IO.File]::WriteAllText((Join-Path $malformedData 'doctors.csv'), "1,Test Doctor,40,General`n")
    [System.IO.File]::WriteAllText((Join-Path $malformedData 'appointments.csv'), "1,1,1,2026-12-28,Checkup`n1,1,1,2026-12-29,Duplicate appointment ID`n2,99,1,2026-12-28,Missing patient`n3,1,99,2026-12-28,Missing doctor`n4,1,1,2026-02-30,Invalid date`n")
    [System.IO.File]::WriteAllLines((Join-Path $malformedDir 'input.txt'), @('admin','admin123','1','3','1','0','0'))
    Push-Location $malformedDir
    $previousPreference = $ErrorActionPreference
    $ErrorActionPreference = 'Continue'
    try { $malformedOutput = @(Get-Content input.txt | & $Executable 2>&1); $malformedExit = $LASTEXITCODE } finally { Pop-Location; $ErrorActionPreference = $previousPreference }
    if ($malformedExit -ne 0) { throw 'Malformed CSV case crashed.' }
    if ([System.IO.File]::ReadAllText((Join-Path $malformedData 'patients.csv')) -ne $patientsRaw) { throw 'Malformed patient data was overwritten.' }
    $appointmentsRaw = "1,1,1,2026-12-28,Checkup`n1,1,1,2026-12-29,Duplicate appointment ID`n2,99,1,2026-12-28,Missing patient`n3,1,99,2026-12-28,Missing doctor`n4,1,1,2026-02-30,Invalid date`n"
    if ([System.IO.File]::ReadAllText((Join-Path $malformedData 'appointments.csv')) -ne $appointmentsRaw) { throw 'Malformed or duplicate appointment data was overwritten.' }
    Assert-Contains ($malformedOutput -join "`n") 'Invalid or duplicate row' 'malformed CSV diagnostics'
    Assert-Contains ($malformedOutput -join "`n") 'existing CSV contains invalid or duplicate rows' 'malformed CSV save refusal'
    $passed++

    $capacityDir = Join-Path $suiteRoot 'capacity'
    $capacityData = Join-Path $capacityDir 'data'
    New-Item -ItemType Directory -Force -Path $capacityData | Out-Null
    $patientRows = for ($i=1; $i -le 500; ++$i) { "$i,Patient$i,30,Condition,000-000-0001" }
    $doctorRows = for ($i=1; $i -le 200; ++$i) { "$i,Doctor$i,40,General" }
    $appointmentRows = for ($i=1; $i -le 1000; ++$i) { "$i,$((($i - 1) % 500) + 1),$((($i - 1) % 200) + 1),2026-12-28,Review" }
    [System.IO.File]::WriteAllLines((Join-Path $capacityData 'patients.csv'), $patientRows)
    [System.IO.File]::WriteAllLines((Join-Path $capacityData 'doctors.csv'), $doctorRows)
    [System.IO.File]::WriteAllLines((Join-Path $capacityData 'appointments.csv'), $appointmentRows)
    [System.IO.File]::WriteAllText((Join-Path $capacityData 'history.csv'), '')
    $capacityInput = @('admin','admin123','1','1','0','2','1','0','3','1')
    for ($i=0; $i -lt 1001; ++$i) { $capacityInput += @('5','1') }
    $capacityInput += @('6','0','0')
    [System.IO.File]::WriteAllLines((Join-Path $capacityDir 'input.txt'), $capacityInput)
    Push-Location $capacityDir
    try { $capacityOutput = @(Get-Content input.txt | & $Executable 2>&1); $capacityExit = $LASTEXITCODE } finally { Pop-Location }
    if ($capacityExit -ne 0) { throw 'Maximum-capacity case crashed.' }
    $capacityText = $capacityOutput -join "`n"
    Assert-Contains $capacityText 'Patient list is full.' 'patient capacity'
    Assert-Contains $capacityText 'Doctor list is full.' 'doctor capacity'
    Assert-Contains $capacityText 'Appointment list is full.' 'appointment capacity'
    Assert-Contains $capacityText 'Waiting queue is full.' 'queue capacity'
    Assert-Contains $capacityText 'Serving patient 1.' 'queue remains usable after capacity'
    $passed++

    $writeFailureDir = Join-Path $suiteRoot 'write-failure'
    $writeFailureData = Join-Path $writeFailureDir 'data'
    New-Item -ItemType Directory -Force -Path $writeFailureData | Out-Null
    $originalPatient = "1,Preserve Me,30,Checkup,000-000-0001`n"
    [System.IO.File]::WriteAllText((Join-Path $writeFailureData 'patients.csv'), $originalPatient)
    foreach ($file in @('doctors.csv','appointments.csv','history.csv')) { [System.IO.File]::WriteAllText((Join-Path $writeFailureData $file), '') }
    New-Item -ItemType Directory -Path (Join-Path $writeFailureData 'patients.csv.tmp') | Out-Null
    [System.IO.File]::WriteAllLines((Join-Path $writeFailureDir 'input.txt'), @('admin','admin123','0'))
    Push-Location $writeFailureDir
    $previousPreference = $ErrorActionPreference
    $ErrorActionPreference = 'Continue'
    try { $writeOutput = @(Get-Content input.txt | & $Executable 2>&1); $writeExit = $LASTEXITCODE } finally { Pop-Location; $ErrorActionPreference = $previousPreference }
    if ($writeExit -ne 0) { throw 'Write-failure case crashed.' }
    Assert-Contains ($writeOutput -join "`n") 'Cannot write data/patients.csv.tmp' 'write failure diagnostic'
    if ([System.IO.File]::ReadAllText((Join-Path $writeFailureData 'patients.csv')) -ne $originalPatient) { throw 'Failed write altered original patient CSV.' }
    $passed++

    Write-Output "Reliability integration cases passed: $passed"
} finally {
    if (Test-Path $suiteRoot) { Remove-Item -LiteralPath $suiteRoot -Recurse -Force }
}
