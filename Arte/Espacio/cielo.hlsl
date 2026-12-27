// Cielo de la plataforma. Todo depende solo de la dirección de la mirada, así que está infinitamente lejos.
struct FE {
  static float H(float3 p){ p=frac(p*float3(.1031,.1030,.0973)); p+=dot(p,p.yzx+33.33); return frac((p.x+p.y)*p.z); }
  static float3 Estrellas(float3 d, float px, float G, float corte, float fuerza, float grosor)
  {
    float3 p=d*G, c=floor(p);
    float s=H(c+7.1);
    if(s<corte) return 0;
    float3 q=normalize(c+.2+.6*float3(H(c+1.3),H(c+2.7),H(c+5.9)));
    float3 v=d-q;
    float m=(s-corte)/(1-corte);
    float r=px*grosor*(.7+.75*m*m*m);
    float t=H(c+11.7);
    float3 col=t<.2 ? float3(1,.62,.38) : t<.55 ? float3(1,.9,.76) : t<.85 ? float3(.86,.92,1) : float3(.55,.71,1);
    return col*exp(-dot(v,v)/(r*r))*fuerza*(.1+m*m*m*m*m);
  }
};
float3 d=normalize(Dir), S=normalize(Sol), C=normalize(Planeta);
float px=max(length(fwidth(d)),1e-5);

// ---- estrellas y galaxia ----
float3 GZ=normalize(float3(.42,.55,.72)), GX=normalize(cross(GZ,float3(.86,-.5,.1))), GY=cross(GZ,GX);
float lat=asin(clamp(dot(d,GZ),-1,1)), lon=atan2(dot(d,GY),dot(d,GX));
float3 gal=0;
if(abs(lat)<.663) gal=Galaxia.SampleLevel(GalaxiaSampler,float2(lon/6.2831853+.5,.5+lat/1.326),0).rgb;
float cerca=exp(-lat*lat*9);
float3 e=FE::Estrellas(d,px,22,.93,13,.9)+FE::Estrellas(d,px,64,.95-.12*cerca,2.2,.66)+FE::Estrellas(d.yzx,px,170,.93-.38*cerca,.42,.55);
float3 fondo=float3(.0011,.0016,.0032)+gal*gal*.12+gal*.012+e*.42*pow(min(1,.0017/px),1.7);   // con pocos píxeles cada estrella es más grande: se apaga para no parecer nieve

// ---- sol ----
float cs=dot(d,S), as=acos(clamp(cs,-1,1));
float3 sol=float3(1,.95,.86)*(70*smoothstep(.0125,.0105,as)+1.7*exp(-as*42)+.16*exp(-as*8.5));

// ---- luna ----
float3 L=normalize(Luna); const float sl=RadioLuna;
float bl=dot(d,L), dl=bl*bl-(1-sl*sl);
float ml=bl>0 ? saturate(dl/max(fwidth(dl),1e-7)+.5) : 0;
if(ml>0)
{
  float3 n=(d*(bl-sqrt(max(dl,0)))-L)/sl;
  float3 T=normalize(cross(L,float3(0,0,1))), B=cross(T,L);
  float3 q=TexLuna.SampleLevel(TexLunaSampler,float2(dot(n,T),dot(n,B))*.5+.5,0).rgb;
  float3 nn=normalize(n-(q.r-.5)*T*1.15-(q.g-.5)*B*1.15);
  float l=pow(saturate(dot(nn,S)),.75)*smoothstep(-.05,.1,dot(n,S));
  fondo=lerp(fondo,float3(1,.95,.87)*q.b*(l*.5)+float3(.004,.006,.01)*q.b,ml);
  sol*=1-ml;
}

// ---- planeta: esfera analítica, con borde perfecto a cualquier resolución ----
const float s=RadioPlaneta;
float b=dot(d,C), disc=b*b-(1-s*s);
float mp=b>0 ? saturate(disc/max(fwidth(disc),1e-7)+.5) : 0;
float3 nl=normalize(d*b-C);                                     // normal en el punto rasante
float alto=b>0 ? max(0,sqrt(saturate(1-b*b))/s-1) : 9;
float dia=smoothstep(-.2,.3,dot(nl,S));
float haciaSol=pow(saturate(cs),7);
float3 aire=(float3(.09,.32,1)*exp(-alto*46)+float3(.32,.66,1)*exp(-alto*210)*1.5)*dia;
aire+=float3(1,.42,.13)*exp(-alto*120)*haciaSol*1.4*smoothstep(-.35,0,dot(nl,S));
aire*=smoothstep(0,.3,b);
float3 T=normalize(cross(C,float3(.15,.1,1))), B=cross(T,C);
float3 n=(d*(b-sqrt(max(disc,0)))-C)/s;
float2 uv=float2(dot(n,T),dot(n,B))/1.12+float2(.18,.86)+Tiempo*float2(.00042,.00013);
float3 col=TexPlaneta.Sample(TexPlanetaSampler,uv).rgb;
float3 dat=TexDatos.Sample(TexDatosSampler,uv).rgb;
float2 un=uv+Tiempo*float2(.00006,-.00003);
float2 su=float2(dot(S,T),dot(S,B));
float nub=TexDatos.Sample(TexDatosSampler,un).r;
float det=TexDatos.Sample(TexDatosSampler,un*6.7+.31).r;
nub=saturate((nub*(.8+.55*det)-.1)*1.08);
float som=TexDatos.Sample(TexDatosSampler,un+su*.0035).r;
float rel=saturate(.5+(nub-TexDatos.Sample(TexDatosSampler,un+su*.0016).r)*2.2);
float ndl=dot(n,S), luz=pow(saturate(ndl+.02),.8);
float3 tinte=lerp(float3(1,.36,.12),float3(1,.97,.92),smoothstep(0,.32,ndl));
float3 r=reflect(-S,n);
float brillo=pow(saturate(dot(r,-d)),26)*dat.b*(1-nub)*.9+pow(saturate(dot(r,-d)),160)*dat.b*(1-nub)*2;
float3 suelo=col*col*1.25*(1-.62*som)+brillo;
suelo=lerp(suelo,(.5+.75*rel)*float3(.95,.98,1.04),nub);
float3 p=suelo*luz*tinte*.62;
// Ciudades: el mapa dice dónde hay gente y el ruido fino las parte en puntos de luz.
float punto=TexDatos.Sample(TexDatosSampler,uv*9.1).g+TexDatos.Sample(TexDatosSampler,uv.yx*17.3+.4).g;
p+=float3(1,.56,.2)*dat.g*dat.g*(.12+1.5*saturate(punto))*(1-nub*.85)*smoothstep(.1,-.12,ndl)*.8;
float rasante=1-saturate(dot(n,-d));
p=lerp(p,float3(.12,.38,1)*(.62*smoothstep(-.18,.35,ndl)),saturate(pow(rasante,2.6)*.86));
p+=float3(.04,.13,.36)*smoothstep(-.1,.5,ndl)*(.05+.4*rasante);
p+=float3(1,.38,.1)*pow(rasante,5)*haciaSol*1.1;
float3 fuera=(fondo+sol)*(1-saturate(dot(aire,.7)))+aire;
return lerp(fuera,p,mp)*Brillo;
