// A loopback-only test harness passes the generated code to the second
// window over stdin. It never writes the code to a log or to the clipboard.
import {unstable_dev} from "wrangler";
import {createServer} from "node:http";
import {connect} from "node:net";
import {spawn} from "node:child_process";
import {once} from "node:events";
const worker=await unstable_dev("worker.mjs",{local:true,ip:"127.0.0.1",port:0,persist:false,experimental:{disableExperimentalWarning:true}});
let game;
const server=createServer(async(req,res)=>{
  let body="";
  for await (const chunk of req) body+=chunk;
  if (!/^\/(create|join|poll|answer|close)$/.test(req.url)) return res.writeHead(404).end();
  const response=await fetch("http://127.0.0.1:"+worker.port+req.url,{method:"POST",body});
  if (req.url==="/create" && response.ok) game.stdin.end(JSON.parse(body).code+"\n");
  res.writeHead(response.status).end(await response.text());
});
// Forward the optional upgrade only to this test's loopback Worker.
server.on("upgrade",(req,socket,head)=>{
  if(req.url!=="/relay")return socket.destroy();
  const upstream=connect(worker.port,"127.0.0.1",()=>{
    upstream.write("GET /relay HTTP/1.1\r\n"+Object.entries(req.headers)
      .map(([k,v])=>k+": "+v).join("\r\n")+"\r\n\r\n");
    upstream.write(head);
    socket.pipe(upstream).pipe(socket);
  });
  socket.on("error",()=>upstream.destroy());
  upstream.on("error",()=>socket.destroy());
});
try{
  server.listen(0,"127.0.0.1");
  await once(server,"listening");
  game=spawn("powershell.exe",["-NoProfile","-ExecutionPolicy","RemoteSigned","-File","test-games.ps1",
    "http://127.0.0.1:"+server.address().port],{stdio:["pipe","inherit","inherit"],windowsHide:true});
  const [status]=await once(game,"exit");
  if(status!==0)process.exitCode=1;
}finally{server.close();await worker.stop();}
