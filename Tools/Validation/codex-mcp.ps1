param([string]$Tool,[string]$ArgsJson='{}',[string]$PythonFile='')
$a=ConvertFrom-Json -AsHashtable $ArgsJson
if($PythonFile){$a=@{script=@{content=(Get-Content -Raw -LiteralPath $PythonFile);language='Python'}}; $Tool='execute_python'}
$p=@{name='call_tool';arguments=@{toolset_name='editor_toolset.toolsets.python_scripting.PythonScriptingTools';tool_name=$Tool;arguments=$a}}
$b=@{jsonrpc='2.0';id=(Get-Random -Minimum 100 -Maximum 2000000000);method='tools/call';params=$p}|ConvertTo-Json -Depth 40
$r=Invoke-RestMethod http://127.0.0.1:8000/mcp -Method Post -ContentType 'application/json' -Headers @{Accept='application/json, text/event-stream';'Mcp-Session-Id'='3dfb8f1447531305ee635380825bc852'} -Body $b
foreach($c in $r.result.content){if($c.text){$c.text}}



