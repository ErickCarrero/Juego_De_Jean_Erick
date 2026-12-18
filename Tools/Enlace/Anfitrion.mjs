// Node 22+. Solo escucha en el equipo anfitrión. Unreal nunca recibe teclas del sistema.
import {createServer} from 'node:http';
import {randomBytes,randomInt} from 'node:crypto';
import {readFileSync,existsSync} from 'node:fs';
import {spawn} from 'node:child_process';
import {createSocket} from 'node:dgram';
import {fileURLToPath} from 'node:url';
import {join,resolve} from 'node:path';
const dir=fileURLToPath(new URL('.',import.meta.url));
const project=resolve(dir,'../..','JeanErick.uproject');
const engine=process.env.UE59 || join(process.env.USERPROFILE,'Epic Games','UE_5.9');
const exe=join(engine,'Engine','Binaries','Win64','UnrealEditor.exe');

if(!existsSync(exe)) throw Error('Define UE59 con la carpeta de Unreal Engine 5.9.');
const key=randomBytes(16).toString('hex');
const udpPort=randomInt(29000,47000);
const path='/'+randomBytes(20).toString('hex');
const html=readFileSync(join(dir,'Invitado.html'),'utf8').replace('data-modo="visita"','data-modo="anfitrion"');
const udp=createSocket('udp4');
const game='127.0.0.1';
let origin;
const server=createServer((req,res)=>{
  const end=(code,body='')=>{res.writeHead(code,{'Content-Type':'text/html; charset=utf-8','Cache-Control':'no-store','Referrer-Policy':'no-referrer','X-Frame-Options':'DENY'});res.end(body)};
  if(req.headers.host!==origin.slice(7) || req.url!==path) return end(404);
  if(req.method==='GET') return end(200,html);
  if(req.method!=='POST'||req.headers.origin!==origin||req.headers['content-length']!=='6'||req.headers['x-duo']!=='2') return end(403);
  let chunks=[];
  req.on('data',data=>chunks.push(data)).on('end',()=>{
    const data=Buffer.concat(chunks);
    if(data.length!==6) return end(400);
    udp.send(Buffer.concat([Buffer.from(key),data]),udpPort,game);
    end(204);
  });
});
server.listen(0,game,()=>{
  origin='http://'+game+':'+server.address().port;
  const local=origin+path;
  console.log('Panel privado de este PC (no compartir): '+local);

  const ue=spawn(exe,[project,'-game','-dx11','-windowed','-ResX=1600','-ResY=900','-NoSplash','-PuertoDuo='+udpPort,'-EnlaceLocal='+key],{stdio:'ignore'});
  ue.on('error',e=>{console.error(e);process.exit(1)});
  ue.on('exit',code=>process.exit(code||0));
  spawn('rundll32.exe',['url.dll,FileProtocolHandler',local],{windowsHide:true});
  console.log('Veta-9 > F8. Comparte solamente la ventana del juego. Cierra esta consola para cortar el control.');
});
