import {networkInterfaces} from 'node:os';
import {isIPv4} from 'node:net';
import {randomBytes} from 'node:crypto';
import {existsSync} from 'node:fs';
import {spawn} from 'node:child_process';
import {createInterface} from 'node:readline/promises';
import {resolve,join} from 'node:path';
import {fileURLToPath} from 'node:url';

const project=resolve(fileURLToPath(new URL('..',import.meta.url)),'JeanErick.uproject');
const ue=process.env.UE59 || join(process.env.USERPROFILE,'Epic Games','UE_5.9');
const exe=join(ue,'Engine','Binaries','Win64','UnrealEditor.exe');
const map='/Game/ThirdPerson/Lvl_ThirdPerson?listen?game=/Script/JeanErick.PartidaVeta';
const priv=ip=>{
 if(!isIPv4(ip))return false;
 const [a,b]=ip.split('.').map(Number);
 return a===10 || a===127 || (a===172 && b>=16 && b<32) || (a===192 && b===168) || (a===100 && b>=64 && b<128);
};
function cliente(s){
 const [ip,key,...rest]=s.trim().split('/');
 if(!priv(ip)||rest.length||!/^[a-f0-9]{24}$/.test(key||''))throw Error('Invitación inválida. Copia la dirección y el código completos.');
 return ip+':7777?Clave='+key;
}
function ranura(valor){
 const id=valor.trim()||'1';
 if(!/^[0-3]$/.test(id))throw Error('Usa 1, 2, 3 o 0 para jugar sin guardar.');
 return '-RanuraVeta='+id;
}
function piloto(valor,base){
 const alias=valor.trim().normalize('NFC')||base;
 if(!/^[A-Za-z0-9ÁÉÍÓÚÜÑáéíóúüñ_-]{1,16}$/.test(alias))throw Error('Usa hasta 16 letras, números, guiones o guiones bajos.');
 return '?Piloto='+alias;
}
async function main(){
 if(process.argv.includes('--comprobar')){
  for(const ip of ['10.1.1.8','127.0.0.1','192.168.1.77','100.112.14.29','172.20.0.2'])cliente(ip+'/0123456789abcdef01234567');
  for(const s of ['foo','1.1.1.1/0123456789abcdef01234567','127.0.0.1/?listen','192.168.0.3/abcd']){
   let ok=false;try{cliente(s)}catch{ok=true}if(!ok)throw Error(s)
  }
  if(ranura('')!=='-RanuraVeta=1'||ranura('0')!=='-RanuraVeta=0')throw Error('ranura');
  for(const v of ['4','../1','1 -RedQA']){let ok=false;try{ranura(v)}catch{ok=true}if(!ok)throw Error(v)}
  if(piloto(" Fred ","Archer")!=="?Piloto=Fred" || piloto("","Filo")!=="?Piloto=Filo")throw Error('alias');
  for(const v of ["A?listen","foo/bar","9".repeat(17)]){let ok=false;try{piloto(v,"Archer")}catch{ok=true}if(!ok)throw Error(v)}
  console.log('RED_LANZADOR_OK');return;
 }
 if(!existsSync(exe))throw Error('Define UE59 con la carpeta UE_5.9.');
 const io=createInterface({input:process.stdin,output:process.stdout});
 const args=[];
 try{
  console.log('SUSPICIOUS GOODS     Patrulla cooperativa para dos\n1  Crear partida\n2  Unirse a partida');
  const modo=(await io.question('Elige 1 o 2 > ')).trim();
  const clase=(await io.question('Personaje: 1 Filo / 2 Archer / 3 Vado / 4 Brasa / 5 Giro > ')).trim()||modo;
  if(!['1','2','3','4','5'].includes(clase))throw Error('Personaje inválido.');
  const base=['Filo','Archer','Vado','Brasa','Giro'][clase-1];
  const nombre=piloto(await io.question('Nombre de juego (Enter = '+base+') > '),base)+'?ClaseVeta='+base;
  if(modo==='1'){
   const redes=Object.entries(networkInterfaces()).flatMap(([nombre,ips])=>ips.filter(x=>!x.internal&&priv(x.address)).map(x=>({nombre,ip:x.address})));
   if(!redes.length)throw Error('Conecta una red privada o una VPN entre los dos equipos.');
   redes.forEach((r,i)=>console.log((i+1)+'  '+r.nombre+'  '+r.ip));
   const r=redes[Number(await io.question('Red compartida con Fred (número) > '))-1];
   if(!r)throw Error('Elige una red de la lista.');
   console.log('Cada equipo conserva las cuentas del anfitrión y del invitado en esta PC. Usa otra ranura si cambias de compañero.');
   args.push(ranura(await io.question('Equipo 1, 2 o 3 (Enter = 1) · 0 sin guardar > ')));
   const key=randomBytes(12).toString('hex');
   const dif=(await io.question('Dificultad: 1 Tranquila / 2 Normal / 3 Dura (Enter = 2) > ')).trim()||'2';
   if(!['1','2','3'].includes(dif))throw Error('Dificultad inválida.');
   args.unshift(map+nombre+'?Dificultad='+(dif-1),'-port=7777','-MULTIHOME='+r.ip,'-ClaveVeta='+key);
   console.log('\nInvitación privada de esta partida (envíala cuando veas la mina)\n\n'+r.ip+'/'+key+'\n');
  }else if(modo==='2'){
   args.push(cliente(await io.question('Pega la invitación del anfitrión > '))+nombre);
  }else throw Error('Opción inválida.');
 }finally{io.close()}
 const run=spawn(exe,[project,...args,'-game','-RedVeta','-SinMenu','-dx11','-windowed','-ResX=1600','-ResY=900','-NoSplash'],{stdio:'ignore'});
 run.on('error',e=>{console.error(e.message);process.exitCode=1});
 run.on('exit',code=>{process.exitCode=code||0});
}
main().catch(e=>{console.error(e.message);process.exitCode=1});
