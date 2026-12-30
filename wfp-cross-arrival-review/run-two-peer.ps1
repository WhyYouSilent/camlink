# Source-only review: run only under a disposable GitHub-hosted Windows Server 2025 job.
# No user PC, no product external endpoints, no WSL enable/install, one pinned official MCR pull only, no
# opening host-wide firewall rules or changing VPN. Skip/fail on missing prerequisites.
[CmdletBinding()]
param([string]$Exe=(Join-Path $PSScriptRoot 'wfp-two-peer.exe'))
$ErrorActionPreference='Stop'
if($env:GITHUB_ACTIONS -cne 'true' -or $env:RUNNER_ENVIRONMENT -cne 'github-hosted' -or $env:RUNNER_OS -cne 'Windows' -or
   $env:CLWFP_TWO_PEER_DISPOSABLE -cne '1' -or $env:GITHUB_REPOSITORY -cne 'WhyYouSilent/camlink' -or $env:GITHUB_REF -cne 'refs/heads/camlink-wfp-lab'){throw 'REFUSED_NOT_DISPOSABLE_CI'}
$os=Get-CimInstance Win32_OperatingSystem
if($os.ProductType -eq 1 -or $os.BuildNumber -ne '26100'){throw 'UNCONFIRMED_SERVER2025'}
$exe=(Resolve-Path -LiteralPath $Exe).Path
if(-not $exe.StartsWith((Resolve-Path -LiteralPath $PSScriptRoot).Path+[IO.Path]::DirectorySeparatorChar,[StringComparison]::OrdinalIgnoreCase)){throw 'Invalid fixture binary path'}
function Require-PrivateIP([string]$v){
 $ip=$null;if(-not [Net.IPAddress]::TryParse($v,[ref]$ip) -or $ip.AddressFamily -ne [Net.Sockets.AddressFamily]::InterNetwork -or
  $v -notmatch '^(10\.|172\.(1[6-9]|2[0-9]|3[01])\.|192\.168\.)'){throw 'Not private IPv4 lab endpoint'}
 return $ip.ToString()
}
function Invoke-Bounded([string]$File,[string[]]$Arguments,[int]$TimeoutMs=25000){
 $si=[Diagnostics.ProcessStartInfo]::new();$si.FileName=$File;$si.UseShellExecute=$false;$si.RedirectStandardOutput=$true;$si.RedirectStandardError=$true;$si.CreateNoWindow=$true
 foreach($x in $Arguments){$si.ArgumentList.Add($x)}
 $p=[Diagnostics.Process]::Start($si)
 try{
  $stdout=$p.StandardOutput.ReadToEndAsync();$stderr=$p.StandardError.ReadToEndAsync()
  if(-not $p.WaitForExit($TimeoutMs)){try{$p.Kill($true)}catch{};throw 'LAB_CHILD_TIMEOUT'}
  if($p.ExitCode -ne 0){throw "LAB_CHILD_EXIT_$($p.ExitCode)"}
  return $stdout.Result.Replace([string][char]0,'').Trim()
 }finally{$p.Dispose()}
}
# Docker engine and built-in WSL2 must already exist. Never enable/install them.
$docker=(Get-Command docker.exe -ErrorAction Stop).Source
$wsl=(Get-Command wsl.exe -ErrorAction Stop).Source
# Confirm local Docker named-pipe endpoint before any image retrieval. No
# registry credentials or inherited remote Docker daemon are accepted.
if($env:DOCKER_HOST -and $env:DOCKER_HOST -cne 'npipe:////./pipe/docker_engine'){throw 'REFUSED_REMOTE_DOCKER_HOST'}
if($env:DOCKER_CONTEXT -and $env:DOCKER_CONTEXT -cne 'default'){throw 'REFUSED_REMOTE_DOCKER_CONTEXT'}
if($env:DOCKER_TLS_VERIFY -or $env:DOCKER_CERT_PATH){throw 'REFUSED_DOCKER_TLS_REMOTE'}
if((Invoke-Bounded $docker @('context','show')) -cne 'default'){throw 'REFUSED_NONDEFAULT_DOCKER_CONTEXT'}
$context=ConvertFrom-Json (Invoke-Bounded $docker @('context','inspect','--format','{{json .}}','default'))
if($context.Endpoints.docker.Host -cne 'npipe:////./pipe/docker_engine'){throw 'REFUSED_NONLOCAL_DOCKER_ENDPOINT'}
if((Invoke-Bounded $docker @('info','--format','{{.OSType}}')) -cne 'windows'){throw 'UNCONFIRMED_WINDOWS_CONTAINER_ENGINE'}
# Use actual existing WSL2 Ubuntu distro only; never install/convert/modify WSL.
$distroRows=(Invoke-Bounded $wsl @('--list','--verbose')) -split '\r?\n'
$distros=@($distroRows | ForEach-Object { if($_ -match '^\s*\*?\s*(Ubuntu(?:-[0-9.]+)?)\s+\S+\s+2\s*$'){$Matches[1]}})
if($distros.Count -ne 1){throw 'UNCONFIRMED_UNIQUE_WSL2_UBUNTU'}
$dist=$distros[0]
$null=Invoke-Bounded $wsl @('-d',$dist,'--exec','python3','--version')
$route=@(ConvertFrom-Json (Invoke-Bounded $wsl @('-d',$dist,'--exec','ip','-j','-4','route','show','default')))
if($route.Count -ne 1 -or -not $route[0].gateway){throw 'UNCONFIRMED_WSL2_NAT_GATEWAY'}
$wslHost=Require-PrivateIP $route[0].gateway
$reach=@(ConvertFrom-Json (Invoke-Bounded $wsl @('-d',$dist,'--exec','ip','-j','-4','route','get',$wslHost)))
if($reach.Count -ne 1 -or -not $reach[0].prefsrc -or $reach[0].dev -eq 'lo' -or $reach[0].gateway){throw 'UNCONFIRMED_WSL_DIRECT_ROUTE'}
$wslPeer=Require-PrivateIP $reach[0].prefsrc
$wslDev=[string]$reach[0].dev
if($wslDev -cnotmatch '^[A-Za-z0-9._-]{1,32}$'){throw 'UNCONFIRMED_WSL_INTERFACE'}
function To-U32([string]$ip){$b=[Net.IPAddress]::Parse($ip).GetAddressBytes();return ([uint64]$b[0]*16777216+[uint64]$b[1]*65536+[uint64]$b[2]*256+[uint64]$b[3])}
function From-U32([uint64]$v){return ('{0}.{1}.{2}.{3}' -f (($v -shr 24)-band 255),(($v -shr 16)-band 255),(($v -shr 8)-band 255),($v-band 255))}
function Invoke-WslRoot([string[]]$ipArgs){return Invoke-Bounded $wsl (@('-d',$dist,'-u','root','--exec','ip')+$ipArgs)}
# Fail before any registry metadata or pull unless existing WSL2 Python/NAT
# route and exact virtual Windows gateway are proved. No WSL install/convert.
$wslIf=@(Get-NetIPAddress -AddressFamily IPv4 -IPAddress $wslHost -ErrorAction Stop)
if($wslIf.Count -ne 1){throw 'UNCONFIRMED_WSL_NAT_HOST'}
$wslAdapter=Get-NetAdapter -InterfaceIndex $wslIf[0].InterfaceIndex
if($wslAdapter.HardwareInterface -or $wslAdapter.Status -ne 'Up'){throw 'UNCONFIRMED_WSL_NAT_VNIC'}
$natMeta=ConvertFrom-Json (Invoke-Bounded $docker @('network','inspect','--format','{{json .}}','nat'))
if($natMeta.Name -cne 'nat' -or $natMeta.Driver -cne 'nat' -or $natMeta.Scope -cne 'local'){throw 'UNCONFIRMED_DOCKER_NAT'}
$dockerRoot=Invoke-Bounded $docker @('info','--format','{{.DockerRootDir}}')
$drive=[IO.Path]::GetPathRoot($dockerRoot)
if(-not $drive -or $drive -notmatch '^[A-Za-z]:\\$'){throw 'UNCONFIRMED_DOCKER_ROOT'}
$disk=[IO.DriveInfo]::new($drive)
if($disk.AvailableFreeSpace -lt 12GB){throw 'INSUFFICIENT_DISPOSABLE_DISK_PRECHECK'}
'WSL2_PYTHON_NAT_WINDOWS_DOCKER_DISK_PREFLIGHT PASS'
# Explicit reviewed branch-only opt-in for one official immutable MCR image.
# Official Microsoft Artifact Registry 2026-12-10:
# https://mcr.microsoft.com/zh-cn/artifact/mar/windows/servercore/tags
# LTSC2025 10.0.26100.34034 manifest list, immutable digest below.
if($env:CLWFP_ALLOW_OFFICIAL_MCR_PULL -cne '1'){throw 'OFFICIAL_MCR_PULL_NOT_AUTHORIZED'}
$repo='mcr.microsoft.com/windows/servercore'
$listDigest='sha256:ff9b3cd907a8ad1f2634cb194f9687eee3f78698a08c39abb66e9752876f3a95'
$expectedVersion='10.0.26100.34034'
function Get-VerifiedMcrManifest([string]$Digest,[string]$MediaType){
 if($Digest -cnotmatch '^sha256:[0-9a-f]{64}$' -or $MediaType -notin @('application/vnd.docker.distribution.manifest.list.v2+json','application/vnd.docker.distribution.manifest.v2+json')){throw 'REFUSED_MANIFEST_ARGUMENT'}
 $handler=[Net.Http.HttpClientHandler]::new();$handler.AllowAutoRedirect=$false;$handler.UseDefaultCredentials=$false;$handler.UseProxy=$false
 $client=[Net.Http.HttpClient]::new($handler);$client.Timeout=[TimeSpan]::FromSeconds(15);$client.MaxResponseContentBufferSize=131072
 $res=$null
 try{
  $client.DefaultRequestHeaders.Accept.Add([Net.Http.Headers.MediaTypeWithQualityHeaderValue]::new($MediaType))
  $url='https://mcr.microsoft.com/v2/windows/servercore/manifests/'+$Digest
  $res=$client.GetAsync($url).GetAwaiter().GetResult()
  if([int]$res.StatusCode -ne 200 -or $res.Content.Headers.ContentType.MediaType -cne $MediaType){throw 'UNCONFIRMED_MCR_MANIFEST_RESPONSE'}
  $raw=$res.Content.ReadAsByteArrayAsync().GetAwaiter().GetResult()
  $actual='sha256:'+([Convert]::ToHexString([Security.Cryptography.SHA256]::HashData($raw))).ToLowerInvariant()
  if($actual -cne $Digest -or $raw.Length -gt 131072){throw 'MCR_MANIFEST_DIGEST_MISMATCH'}
  $json=ConvertFrom-Json ([Text.UTF8Encoding]::new($false,$true).GetString($raw))
  if($json.schemaVersion -ne 2 -or $json.mediaType -cne $MediaType){throw 'MCR_MANIFEST_FORMAT'}
  return $json
 }finally{if($res){$res.Dispose()};$client.Dispose();$handler.Dispose()}
}
$list=Get-VerifiedMcrManifest $listDigest 'application/vnd.docker.distribution.manifest.list.v2+json'
$matching=@($list.manifests|Where-Object {$_.platform.os -ceq 'windows' -and $_.platform.architecture -ceq 'amd64' -and $_.platform.'os.version' -ceq $expectedVersion})
if($matching.Count -ne 1 -or $matching[0].digest -cnotmatch '^sha256:[0-9a-f]{64}$' -or $matching[0].mediaType -cne 'application/vnd.docker.distribution.manifest.v2+json'){throw 'UNCONFIRMED_MCR_AMD64_CHILD'}
$child=[string]$matching[0].digest;$manifest=Get-VerifiedMcrManifest $child 'application/vnd.docker.distribution.manifest.v2+json'
if($manifest.config.digest -cnotmatch '^sha256:[0-9a-f]{64}$' -or @($manifest.layers).Count -lt 1 -or @($manifest.layers).Count -gt 32){throw 'MCR_CHILD_MANIFEST_INVALID'}
$compressedBytes=[uint64]0
foreach($layer in $manifest.layers){
 if($layer.digest -cnotmatch '^sha256:[0-9a-f]{64}$' -or [long]$layer.size -le 0 -or [long]$layer.size -gt 8GB){throw 'MCR_LAYER_INVALID'}
 $compressedBytes += [uint64]$layer.size
 if($compressedBytes -gt 8GB){throw 'MCR_IMAGE_SIZE_BOUND'}
}
$disk=[IO.DriveInfo]::new($drive)
if($disk.AvailableFreeSpace -lt [Math]::Max(12GB,2*$compressedBytes)){throw 'INSUFFICIENT_DISPOSABLE_DISK'}
# New empty process-local Docker client config inside disposable RUNNER_TEMP.
# Does not touch the user's or runner's existing Docker credentials/config.
$dockerConfig=Join-Path $env:RUNNER_TEMP ('clwfp-docker-config-'+[Guid]::NewGuid().ToString('N'))
if(Test-Path -LiteralPath $dockerConfig){throw 'DOCKER_CONFIG_COLLISION'}
New-Item -ItemType Directory -Path $dockerConfig -ErrorAction Stop|Out-Null
if((Get-Item -LiteralPath $dockerConfig).Attributes -band [IO.FileAttributes]::ReparsePoint){throw 'DOCKER_CONFIG_REPARSE'}
$env:DOCKER_CONFIG=$dockerConfig
$env:DOCKER_HOST='npipe:////./pipe/docker_engine'
Write-Host "MCR_PINNED_AMD64_CHILD=$child COMPRESSED_LAYER_BYTES=$compressedBytes"
$imageRef="$repo@$child"
# One bounded pull only, with the content address from the exact published
# manifest. Docker verifies manifest/config/layer digests; no tag fallback.
$cached=@(Invoke-Bounded $docker @('image','ls','--digests','--format','{{.Repository}} {{.Digest}}')|ForEach-Object {$_ -split '?
'})
if($cached -cnotcontains "$repo $child"){
 Write-Host 'OFFICIAL_MCR_PINNED_PULL_START'
 $null=Invoke-Bounded $docker @('pull','--platform','windows/amd64',$imageRef) 300000
}
$meta=ConvertFrom-Json (Invoke-Bounded $docker @('image','inspect','--format','{{json .}}',$imageRef))
if($meta.Id -cne $manifest.config.digest -or $meta.Os -cne 'windows' -or $meta.Architecture -cne 'amd64' -or $meta.OsVersion -cne $expectedVersion -or @($meta.RepoDigests) -cnotcontains $imageRef){throw 'MCR_LOCAL_IMMUTABLE_IMAGE_MISMATCH'}
$image=[string]$meta.Id
'OFFICIAL_MCR_IMMUTABLE_IMAGE_VERIFIED'
$aliasAdded=$false;$wslRouteAdded=$false;$hostRouteAdded=$false;$weakChanged=$false;$priorWeakReceive=$null;$priorWeakSend=$null;$passed=$false;$cleanupOk=$true
$container='clwfp-ci-'+[Guid]::NewGuid().ToString('N');$cid=$null;$proc=$null;$rules=@()
function Get-ExactRule([string]$name,[string]$store='PersistentStore'){
 return @(Get-NetFirewallRule -PolicyStore $store -ErrorAction Stop | Where-Object Name -ceq $name)
}
function Assert-Rule($record,[string]$store='PersistentStore'){
 $rr=@(Get-ExactRule $record.Name $store)
 if($rr.Count -ne 1 -or $rr[0].Direction -ne 'Inbound' -or $rr[0].Action -ne 'Allow' -or $rr[0].Enabled -ne 'True'){throw 'RULE_IDENTITY_UNCERTAIN'}
 $af=$rr[0]|Get-NetFirewallAddressFilter;$pf=$rr[0]|Get-NetFirewallPortFilter;$ap=$rr[0]|Get-NetFirewallApplicationFilter;$it=$rr[0]|Get-NetFirewallInterfaceFilter
 if(@($af.LocalAddress).Count -ne 1 -or $af.LocalAddress -ne $record.Local -or @($af.RemoteAddress).Count -ne 1 -or $af.RemoteAddress -ne $record.Remote -or
   $pf.Protocol -ne $record.Protocol -or $pf.LocalPort -ne [string]$record.Port -or $ap.Program -ine $exe -or $it.InterfaceAlias -ne $record.Interface){throw 'RULE_DESCRIPTOR_UNCERTAIN'}
}
function Read-LineExact([string]$expected){
 $task=$proc.StandardOutput.ReadLineAsync()
 if(-not $task.Wait(30000) -or $task.Result -cne $expected){throw "UNCONFIRMED_NATIVE_$expected"}
}
function Send-Line([string]$text){$proc.StandardInput.WriteLine($text);$proc.StandardInput.Flush()}
function Invoke-PeerPhase([string]$label,[bool]$allowA,[bool]$allowB){
 $nonce=[Guid]::NewGuid().ToString('N')
 Send-Line $nonce
 Read-LineExact "READY $label"
 $linuxCode=Get-Content -LiteralPath (Join-Path $PSScriptRoot 'peer_wsl.py') -Raw
 $wsCode=Get-Content -LiteralPath (Join-Path $PSScriptRoot 'peer_windows.ps1') -Raw
 $invocation="& {"+$wsCode+"} -HostAddress '$aHost' -SourceAddress '$aPeer' -Nonce '$nonce'"
 $encoded=[Convert]::ToBase64String([Text.Encoding]::Unicode.GetBytes($invocation))
 $a=Invoke-Bounded $docker @('exec',$cid,'powershell.exe','-NoProfile','-NonInteractive','-EncodedCommand',$encoded) 18000
 $b=Invoke-Bounded $wsl @('-d',$dist,'--exec','python3','-c',$linuxCode,$aHost,$bPeer,$nonce) 18000
 $pattern='^PEER TCP=(ALLOW|DENY|BAD) UDP=(ALLOW|DENY|BAD) TPORT=([0-9]{1,5}) UPORT=([0-9]{1,5})$'
 if($a -cnotmatch $pattern){throw 'UNCONFIRMED_PEER_REPORT_A'};$a1=$Matches[1];$a2=$Matches[2];$at=[int]$Matches[3];$au=[int]$Matches[4]
 if($b -cnotmatch $pattern){throw 'UNCONFIRMED_PEER_REPORT_B'};$b1=$Matches[1];$b2=$Matches[2];$bt=[int]$Matches[3];$bu=[int]$Matches[4]
 if(@($at,$au,$bt,$bu|Where-Object {$_ -lt 1024 -or $_ -gt 65535}).Count){throw 'INVALID_PEER_PORT'}
 Send-Line "CHECK $at $au $bt $bu"
 Read-LineExact "OBS $label PASS"
 $expectedA=if($allowA){'ALLOW'}else{'DENY'};$expectedB=if($allowB){'ALLOW'}else{'DENY'}
 if($a1 -cne $expectedA -or $a2 -cne $expectedA -or $b1 -cne $expectedB -or $b2 -cne $expectedB){throw "UNCONFIRMED_PEER_$label"}
}
try{
 $cid=Invoke-Bounded $docker @('run','--detach','--pull','never','--isolation','process','--network','nat','--name',$container,$image,'powershell.exe','-NoProfile','-NonInteractive','-Command','Start-Sleep -Seconds 480') 45000
 if($cid -cnotmatch '^[a-f0-9]{64}$'){throw 'Invalid created peer identity'}
 $inspect=ConvertFrom-Json (Invoke-Bounded $docker @('inspect','--format','{{json .NetworkSettings.Networks.nat}}',$cid))
 $aHost=Require-PrivateIP $inspect.Gateway;$aPeer=Require-PrivateIP $inspect.IPAddress;$bHost=$wslHost
 if($aHost -eq $bHost -or $aPeer -eq $wslPeer -or $aHost -eq $aPeer -or $bHost -eq $wslPeer){throw 'UNCONFIRMED_DISTINCT_PEERS'}
 $h1=@(Get-NetIPAddress -AddressFamily IPv4 -IPAddress $aHost -ErrorAction Stop)
 $h2=@(Get-NetIPAddress -AddressFamily IPv4 -IPAddress $bHost -ErrorAction Stop)
 if($h1.Count -ne 1 -or $h2.Count -ne 1 -or $h1[0].InterfaceIndex -eq $h2[0].InterfaceIndex){throw 'UNCONFIRMED_DISTINCT_HOST_VNIC'}
 $v1=Get-NetAdapter -InterfaceIndex $h1[0].InterfaceIndex;$v2=Get-NetAdapter -InterfaceIndex $h2[0].InterfaceIndex
 if($v1.HardwareInterface -or $v2.HardwareInterface -or $v1.Status -ne 'Up' -or $v2.Status -ne 'Up'){throw 'REFUSED_NOT_TWO_LAB_VNIC'}
 $prefix=[int]$h1[0].PrefixLength;if($prefix -lt 16 -or $prefix -gt 30){throw 'INVALID_SELECTED_CIDR'}
 $block=[uint64][Math]::Pow(2,32-$prefix);$net=[uint64]([Math]::Floor((To-U32 $aHost)/$block)*$block);$broadcast=$net+$block-1
 # Select free address in isolated Docker NAT prefix, excluding every current local
 # and Docker NAT endpoint. No ARP spoofing; it is an explicit WSL /32 lab alias.
 $nat=ConvertFrom-Json (Invoke-Bounded $docker @('network','inspect','--format','{{json .Containers}}','nat'))
 $used=@($aHost,$aPeer,$bHost,$wslPeer)+@(Get-NetIPAddress -AddressFamily IPv4|ForEach-Object IPAddress)
 if($nat){$used+=@($nat.PSObject.Properties|ForEach-Object {($_.Value.IPv4Address -split '/')[0]})}
 $bPeer=$null
 for($offset=2;$offset -lt [Math]::Min([int64]$block-1,64);$offset++){
  $candidate=From-U32 ($broadcast-$offset)
  if($candidate -notin $used -and -not @(Get-NetRoute -AddressFamily IPv4 -DestinationPrefix "$candidate/32" -ErrorAction SilentlyContinue).Count){$bPeer=Require-PrivateIP $candidate;break}
 }
 if(-not $bPeer){throw 'NO_UNUSED_PRIVATE_ALIAS'}
 # Refuse replacement of preexisting route or alias inside WSL. These commands
 # modify only the disposable lab guest and temporary host vNIC, never production.
 $existingRoute=Invoke-WslRoot @('-j','-4','route','show','exact',"$aHost/32")
 if($existingRoute -ne '[]'){throw 'WSL_CROSS_ROUTE_ALREADY_PRESENT'}
 $existingAddr=ConvertFrom-Json (Invoke-WslRoot @('-j','-4','address','show','dev',$wslDev))
 if(@($existingAddr.addr_info|Where-Object local -eq $bPeer).Count){throw 'WSL_ALIAS_ALREADY_PRESENT'}
 $aliasAdded=$true;$null=Invoke-WslRoot @('address','add',"$bPeer/32",'dev',$wslDev)
 $wslRouteAdded=$true;$null=Invoke-WslRoot @('route','add',"$aHost/32",'via',$wslHost,'dev',$wslDev,'src',$bPeer)
 $cross=@(ConvertFrom-Json (Invoke-WslRoot @('-j','-4','route','get',$aHost,'from',$bPeer)))
 if($cross.Count -ne 1 -or $cross[0].gateway -ne $wslHost -or $cross[0].dev -ne $wslDev){throw 'WSL_CROSS_ROUTE_NOT_PROVEN'}
 $i2=Get-NetIPInterface -AddressFamily IPv4 -InterfaceIndex $h2[0].InterfaceIndex
 $priorWeakReceive=[string]$i2.WeakHostReceive;$priorWeakSend=[string]$i2.WeakHostSend
 if($priorWeakReceive -notin @('Enabled','Disabled') -or $priorWeakSend -notin @('Enabled','Disabled')){throw 'UNCONFIRMED_WEAK_HOST_FLAGS'}
 $weakChanged=$true
 Set-NetIPInterface -AddressFamily IPv4 -InterfaceIndex $h2[0].InterfaceIndex -WeakHostReceive Enabled -WeakHostSend Enabled
 $hostRouteAdded=$true
 $null=New-NetRoute -DestinationPrefix "$bPeer/32" -InterfaceIndex $h2[0].InterfaceIndex -NextHop $wslPeer -PolicyStore ActiveStore -RouteMetric 1
 $rr=@(Get-NetRoute -AddressFamily IPv4 -DestinationPrefix "$bPeer/32" -PolicyStore ActiveStore)
 if($rr.Count -ne 1 -or $rr[0].InterfaceIndex -ne $h2[0].InterfaceIndex -or $rr[0].NextHop -ne $wslPeer){throw 'UNCONFIRMED_ALIAS_RETURN_ROUTE'}
 $i2=Get-NetIPInterface -AddressFamily IPv4 -InterfaceIndex $h2[0].InterfaceIndex
 if($i2.WeakHostReceive -ne 'Enabled' -or $i2.WeakHostSend -ne 'Enabled'){throw 'UNCONFIRMED_WEAK_HOST'}
 # SAME AHost and selected CIDR for both, exact app/protocol/port/remote and
 # per-interface scoped lab firewall only. Pre-guard UDP pktinfo must observe
 # foreign ingress or fail, not interpret anti-spoof/routing failure as a block.
 foreach($pair in @(@($aHost,$aPeer,$h1[0].InterfaceAlias),@($aHost,$bPeer,$h2[0].InterfaceAlias))){
  foreach($proto in @('TCP','UDP')){
   $name='CamLink-CI-'+[Guid]::NewGuid().ToString('N')
   $port=if($proto -eq 'TCP'){51080}else{51082}
   if(@(Get-ExactRule $name).Count -or @(Get-ExactRule $name 'ActiveStore').Count){throw 'FIREWALL_NAME_COLLISION'}
   $record=[pscustomobject]@{Name=$name;Local=$pair[0];Remote=$pair[1];Interface=$pair[2];Protocol=$proto;Port=$port};$rules+= $record
   New-NetFirewallRule -PolicyStore PersistentStore -Name $name -DisplayName $name -Direction Inbound -Action Allow -Enabled True -Profile Any -Program $exe -Protocol $proto -LocalAddress $pair[0] -RemoteAddress $pair[1] -LocalPort $port -InterfaceAlias $pair[2] | Out-Null
   Assert-Rule $record;Assert-Rule $record 'ActiveStore'
  }
 }
 $si=[Diagnostics.ProcessStartInfo]::new();$si.FileName=$exe;$si.UseShellExecute=$false;$si.RedirectStandardInput=$true;$si.RedirectStandardOutput=$true;$si.RedirectStandardError=$true;$si.CreateNoWindow=$true
 foreach($v in @('--disposable-two-peer-fixture-only',$aHost,$aPeer,$bHost,$bPeer)){$si.ArgumentList.Add($v)}
 $proc=[Diagnostics.Process]::Start($si);$procErr=$proc.StandardError.ReadToEndAsync()
 Invoke-PeerPhase BASELINE $true $true
 Read-LineExact 'SAME_SCOPE_DISTINCT_ARRIVAL_LUIDS PASS'
 Invoke-PeerPhase LIVE $true $false
 Read-LineExact 'EXACT_CROSS_ARRIVAL_DROP_IDS PASS'
 Invoke-PeerPhase CLOSED $false $false
 Read-LineExact 'EXACT_CLOSED_DROP_IDS PASS'
 Invoke-PeerPhase RESTORED $true $true
 Read-LineExact 'TWO_PEER_NEW_FLOW_ACCEPTANCE PASS'
 if(-not $proc.WaitForExit(15000) -or $proc.ExitCode -ne 0){throw 'UNCONFIRMED_NATIVE_EXIT'}
 $passed=$true
}finally{
 if($proc){try{$proc.StandardInput.Close()}catch{};if(-not $proc.WaitForExit(10000)){# disposable exact child only, never on a user host
   $proc.Kill();$proc.WaitForExit()
 };$proc.Dispose()}
 foreach($record in $rules){try{
  $rr=@(Get-ExactRule $record.Name);$active=@(Get-ExactRule $record.Name 'ActiveStore')
  if($rr.Count -eq 0 -and $active.Count -eq 0){continue}
  Assert-Rule $record;Assert-Rule $record 'ActiveStore'
  Remove-NetFirewallRule -PolicyStore PersistentStore -Name $record.Name -ErrorAction Stop
  if(@(Get-ExactRule $record.Name).Count -or @(Get-ExactRule $record.Name 'ActiveStore').Count){throw 'RULE_STILL_PRESENT'}
 }catch{$cleanupOk=$false;Write-Warning 'EXACT_RULE_CLEANUP_UNCONFIRMED'}}
 if($hostRouteAdded){try{
  $rr=@(Get-NetRoute -AddressFamily IPv4 -DestinationPrefix "$bPeer/32" -PolicyStore ActiveStore)
  if($rr.Count -ne 1 -or $rr[0].InterfaceIndex -ne $h2[0].InterfaceIndex -or $rr[0].NextHop -ne $wslPeer){throw 'ROUTE_IDENTITY_UNCERTAIN'}
  Remove-NetRoute -InputObject $rr[0] -Confirm:$false -ErrorAction Stop
  if(@(Get-NetRoute -AddressFamily IPv4 -DestinationPrefix "$bPeer/32" -PolicyStore ActiveStore -ErrorAction SilentlyContinue).Count){throw 'ROUTE_STILL_PRESENT'}
 }catch{$cleanupOk=$false;Write-Warning 'EXACT_ROUTE_CLEANUP_UNCONFIRMED'}}
 if($weakChanged){try{
  $i2=Get-NetIPInterface -AddressFamily IPv4 -InterfaceIndex $h2[0].InterfaceIndex
  $v=Get-NetAdapter -InterfaceIndex $h2[0].InterfaceIndex
  if($v.HardwareInterface -or $v.InterfaceGuid -ne $v2.InterfaceGuid -or $i2.WeakHostReceive -ne 'Enabled' -or $i2.WeakHostSend -ne 'Enabled'){throw 'VNIC_IDENTITY_UNCERTAIN'}
  Set-NetIPInterface -AddressFamily IPv4 -InterfaceIndex $h2[0].InterfaceIndex -WeakHostReceive $priorWeakReceive -WeakHostSend $priorWeakSend
  $i2=Get-NetIPInterface -AddressFamily IPv4 -InterfaceIndex $h2[0].InterfaceIndex
  if($i2.WeakHostReceive -ne $priorWeakReceive -or $i2.WeakHostSend -ne $priorWeakSend){throw 'WEAK_FLAGS_NOT_RESTORED'}
 }catch{$cleanupOk=$false;Write-Warning 'EXACT_VNIC_CLEANUP_UNCONFIRMED'}}
 if($wslRouteAdded){try{
  $rr=@(ConvertFrom-Json (Invoke-WslRoot @('-j','-4','route','show','exact',"$aHost/32")))
  if($rr.Count -ne 1 -or $rr[0].dev -ne $wslDev -or $rr[0].gateway -ne $wslHost -or $rr[0].prefsrc -ne $bPeer){throw 'WSL_ROUTE_IDENTITY_UNCERTAIN'}
  $null=Invoke-WslRoot @('route','del',"$aHost/32",'via',$wslHost,'dev',$wslDev,'src',$bPeer)
  if((Invoke-WslRoot @('-j','-4','route','show','exact',"$aHost/32")) -ne '[]'){throw 'WSL_ROUTE_STILL_PRESENT'}
 }catch{$cleanupOk=$false;Write-Warning 'EXACT_WSL_ROUTE_CLEANUP_UNCONFIRMED'}}
 if($aliasAdded){try{
  $a=ConvertFrom-Json (Invoke-WslRoot @('-j','-4','address','show','dev',$wslDev))
  if(@($a.addr_info|Where-Object {$_.local -eq $bPeer -and $_.prefixlen -eq 32}).Count -ne 1){throw 'WSL_ALIAS_IDENTITY_UNCERTAIN'}
  $null=Invoke-WslRoot @('address','del',"$bPeer/32",'dev',$wslDev)
  $a=ConvertFrom-Json (Invoke-WslRoot @('-j','-4','address','show','dev',$wslDev))
  if(@($a.addr_info|Where-Object local -eq $bPeer).Count){throw 'WSL_ALIAS_STILL_PRESENT'}
 }catch{$cleanupOk=$false;Write-Warning 'EXACT_WSL_ALIAS_CLEANUP_UNCONFIRMED'}}
 if($cid -and $cid -cmatch '^[a-f0-9]{64}$'){try{
  if((Invoke-Bounded $docker @('inspect','--format','{{.Id}} {{.Name}}',$cid)) -cne "$cid /$container"){throw 'CONTAINER_IDENTITY_UNCERTAIN'}
  $null=Invoke-Bounded $docker @('rm','-f',$cid)
  if(Invoke-Bounded $docker @('ps','-a','--no-trunc','--filter',"id=$cid",'--format','{{.ID}}')){throw 'CONTAINER_STILL_PRESENT'}
 }catch{$cleanupOk=$false;Write-Warning 'EXACT_CONTAINER_CLEANUP_UNCONFIRMED'}}
 if(-not $cleanupOk){throw 'DISPOSABLE_LAB_CLEANUP_UNCONFIRMED'}
}
if(-not $passed){throw 'UNCONFIRMED_LAB_RESULT'}
'WFP_CROSS_ARRIVAL_NEW_FLOW PASS; NOT REAUTH, IPV6, OUTBOUND OR HOST PRODUCT ACCEPTANCE'






