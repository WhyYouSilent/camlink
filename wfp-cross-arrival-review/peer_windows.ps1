param([Parameter(Mandatory)][string]$HostAddress,[Parameter(Mandatory)][string]$SourceAddress,[Parameter(Mandatory)][string]$Nonce)
$ErrorActionPreference='Stop'
if($HostAddress -notmatch '^(10\.|172\.(1[6-9]|2[0-9]|3[01])\.|192\.168\.)' -or
    $SourceAddress -notmatch '^(10\.|172\.(1[6-9]|2[0-9]|3[01])\.|192\.168\.)' -or $Nonce -cnotmatch '^[0-9a-f]{32}$'){throw 'Not lab target/nonce'}
$bytes=[Text.Encoding]::ASCII.GetBytes($Nonce)
function Test-ExactEcho([bool]$Tcp){
 $s=$null;$port=0
 try{
  if($Tcp){
   $s=[Net.Sockets.Socket]::new([Net.Sockets.AddressFamily]::InterNetwork,[Net.Sockets.SocketType]::Stream,[Net.Sockets.ProtocolType]::Tcp)
   $s.Bind([Net.IPEndPoint]::new([Net.IPAddress]::Parse($SourceAddress),0));$port=$s.LocalEndPoint.Port
   $a=$s.BeginConnect([Net.IPAddress]::Parse($HostAddress),51080,$null,$null)
   if(-not $a.AsyncWaitHandle.WaitOne(3000)){return ('DENY '+$port)}
   $s.EndConnect($a);$s.SendTimeout=3000;$s.ReceiveTimeout=3000
   if($s.Send($bytes) -ne $bytes.Length){return ('BAD '+$port)}
   $result=New-Object byte[] $bytes.Length;$offset=0
   while($offset -lt $result.Length){$n=$s.Receive($result,$offset,$result.Length-$offset,[Net.Sockets.SocketFlags]::None);if($n -le 0){return ('BAD '+$port)};$offset+=$n}
  }else{
   $s=[Net.Sockets.Socket]::new([Net.Sockets.AddressFamily]::InterNetwork,[Net.Sockets.SocketType]::Dgram,[Net.Sockets.ProtocolType]::Udp)
   $s.Bind([Net.IPEndPoint]::new([Net.IPAddress]::Parse($SourceAddress),0));$port=$s.LocalEndPoint.Port
   $s.Connect([Net.IPAddress]::Parse($HostAddress),51082);$s.SendTimeout=3000;$s.ReceiveTimeout=3000
   if($s.Send($bytes) -ne $bytes.Length){return ('BAD '+$port)}
   $result=New-Object byte[] 64;$n=$s.Receive($result);if($n -ne $bytes.Length){return ('BAD '+$port)}
   $result=$result[0..($n-1)]
  }
  if([Text.Encoding]::ASCII.GetString($result) -ceq $Nonce){return ('ALLOW '+$port)};return ('BAD '+$port)
 }catch{
  $e=$_.Exception
  while($e.InnerException){$e=$e.InnerException}
  if($e -is [Net.Sockets.SocketException] -and $e.SocketErrorCode -in @([Net.Sockets.SocketError]::TimedOut,[Net.Sockets.SocketError]::ConnectionRefused,[Net.Sockets.SocketError]::ConnectionReset)){return ('DENY '+$port)}
  return ('BAD '+$port)
 }finally{if($s){$s.Dispose()}}
}
$a=(Test-ExactEcho $true) -split ' ';$b=(Test-ExactEcho $false) -split ' '
"PEER TCP=$($a[0]) UDP=$($b[0]) TPORT=$($a[1]) UPORT=$($b[1])"


