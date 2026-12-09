#version 120
uniform vec2 res;
uniform float time,mass,tilt,yaw,zoom;
float hash(vec2 p){return fract(sin(dot(p,vec2(127.1,311.7)))*43758.5453);}
float noise(vec2 p){vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);return mix(mix(hash(i),hash(i+vec2(1,0)),f.x),mix(hash(i+vec2(0,1)),hash(i+1.),f.x),f.y);}
float fb(vec2 p){return .55*noise(p)+.28*noise(p*2.03)+.12*noise(p*4.11)+.05*noise(p*8.2);}
vec3 sky(vec3 d){vec2 p=vec2(atan(d.z,d.x),asin(clamp(d.y,-1.,1.)));vec2 q=p*180.;vec2 id=floor(q);float h=hash(id);float s=exp(-dot(fract(q)-.5,fract(q)-.5)*95.)*step(.986,h);return vec3(.002,.003,.008)+vec3(.11,.075,.15)*exp(-pow((p.y+.22*sin(p.x*2.))/.24,2.))*pow(fb(p*9.),3.)+mix(vec3(.6,.75,1.),vec3(1.,.75,.48),hash(id+9.))*s*(.5+2.*hash(id+3.));}
vec3 plasma(vec3 p,vec3 v,float m){
float r=length(p.xz)/m,a=atan(p.z,p.x),phase=a-time*2.8/pow(max(r/3.,1.),1.5);
vec2 uv=vec2(cos(phase),sin(phase));float n=fb(uv*5.+vec2(r*2.3,r*.7)),streak=fb(vec2(r*11.,0.)+uv*3.),knots=pow(.5+.5*cos(phase*5.+r*2.+n*3.),6.);
float edge=smoothstep(2.8,3.3,r)*(1.-smoothstep(8.,13.,r)),heat=pow(3./max(r,3.),.75);
float beam=pow(clamp(1.+.32*dot(normalize(vec3(-p.z,0.,p.x)),-v),.6,1.4),3.);
return mix(vec3(1.,.18,.025),vec3(1.,.92,.76),pow(heat,2.))*edge*heat*beam*(.12+1.5*n*streak+2.8*knots);}
void main(){vec2 p=(gl_FragCoord.xy-.5*res)/res.y*2./zoom;float m=sqrt(mass),inc=clamp(tilt,.07,1.45);vec3 eye=vec3(sin(yaw)*cos(inc),sin(inc),cos(yaw)*cos(inc))*24.;vec3 f=normalize(-eye),right=normalize(cross(f,vec3(0,1,0))),up=cross(right,f),v=normalize(f+.65*p.x*right+.65*p.y*up),c=vec3(0.),x=eye;float trans=1.;bool captured=false;
for(int i=0;i<100;i++){float r=length(x);if(r<1.02*m){captured=true;break;}float ds=clamp(r*.075,.06*m,1.6*m);vec3 old=x,acc=-1.5*m*x/(r*r*r);v=normalize(v+(acc-v*dot(acc,v))*ds);x+=v*ds;if(old.y*x.y<0.){vec3 hit=mix(old,x,old.y/(old.y-x.y));float rr=length(hit.xz)/m;if(rr>2.8&&rr<13.){c+=trans*plasma(hit,v,m);trans*=.30;}}if(length(x)>max(30.,30.*m)&&dot(x,v)>0.)break;}
if(!captured)c+=trans*sky(v);gl_FragColor=vec4(pow(1.-exp(-c),vec3(.85)),1.);}
