param([int]$Seconds=20)
$mm=[IO.MemoryMappedFiles.MemoryMappedFile]::CreateOrOpen('Local\JunkiNotch_WacShaderQA_v1',40,[IO.MemoryMappedFiles.MemoryMappedFileAccess]::ReadWrite)
$view=$mm.CreateViewAccessor(0,40,[IO.MemoryMappedFiles.MemoryMappedFileAccess]::Read)
try {
  $deadline=[DateTime]::UtcNow.AddSeconds($Seconds)
  $oldTick=[UInt64]0
  while([DateTime]::UtcNow -lt $deadline){
    $seq1=$view.ReadInt32(0)
    if($seq1 -ne 0 -and ($seq1 -band 1) -eq 0){
      $ver=$view.ReadUInt32(4);$shader=$view.ReadUInt64(8);$fallback=$view.ReadUInt64(16);$tick=$view.ReadUInt64(24);$path=$view.ReadUInt32(32)
      $seq2=$view.ReadInt32(0)
      if($seq1 -eq $seq2 -and $ver -eq 1 -and $tick -ne $oldTick){
        Write-Output ("tick={0} shader={1} fallback={2} path={3}" -f $tick,$shader,$fallback,$path)
        $oldTick=$tick
      }
    }
    Start-Sleep -Milliseconds 250
  }
}finally{$view.Dispose();$mm.Dispose()}