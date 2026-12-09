#define GL_GLEXT_PROTOTYPES
#include <GL/freeglut.h>
#include <GL/glu.h>
#include <GL/glext.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#define PI 3.14159265358979323846
static int W=1200,H=760,mode=0,paused=0,drag=0,lx,ly,wire=0,depth=1,prev,frames,fps,stamp;
static float mass=1,tilt=.13f,yaw=0,zoom=1.35f,t=0,speed=1;
static GLuint prog,sphere;
static float clamp(float x,float a,float b){return fmaxf(a,fminf(b,x));}
static int panel(void){return W>850?270:210;}
static GLuint shader(GLenum type,const char *src){
 GLuint s=glCreateShader(type);glShaderSource(s,1,&src,NULL);glCompileShader(s);
 GLint ok;glGetShaderiv(s,GL_COMPILE_STATUS,&ok);if(!ok){char log[4096];glGetShaderInfoLog(s,sizeof log,NULL,log);fprintf(stderr,"%s\n",log);exit(1);}return s;
}
static void init(void){
 FILE *f=fopen("scene.glsl","rb");if(!f){perror("scene.glsl");exit(1);}
 char buf[32768];size_t n=fread(buf,1,sizeof buf-1,f);fclose(f);buf[n]=0;
 GLuint v=shader(GL_VERTEX_SHADER,"#version 120\nvoid main(){gl_Position=gl_Vertex;}"),s=shader(GL_FRAGMENT_SHADER,buf);
 prog=glCreateProgram();glAttachShader(prog,v);glAttachShader(prog,s);glLinkProgram(prog);GLint ok;glGetProgramiv(prog,GL_LINK_STATUS,&ok);if(!ok){char log[4096];glGetProgramInfoLog(prog,sizeof log,NULL,log);fprintf(stderr,"%s\n",log);exit(1);}glDeleteShader(v);glDeleteShader(s);
 // Reusable polygonal sphere: latitude/longitude tessellation in a display list.
 sphere=glGenLists(1);glNewList(sphere,GL_COMPILE);glutSolidSphere(1,48,32);glEndList( );
 glEnable(GL_NORMALIZE);glEnable(GL_COLOR_MATERIAL);glColorMaterial(GL_FRONT_AND_BACK,GL_AMBIENT_AND_DIFFUSE);
}
static void uf(const char*n,float v){glUniform1f(glGetUniformLocation(prog,n),v);}
static void ball(float x,float y,float z,float r,float a,float b,float c){
 glPushMatrix();glTranslatef(x,y,z);glScalef(r,r,r);glColor3f(a,b,c);glCallList(sphere);glPopMatrix();
}
static void camera(int vw,float target,float distance){
 float a=clamp(tilt+.45f,.2f,1.48f);
 glMatrixMode(GL_PROJECTION);glLoadIdentity();gluPerspective(45,(double)vw/H,.1,150);
 glMatrixMode(GL_MODELVIEW);glLoadIdentity();distance/=zoom;
 gluLookAt(distance*sin(yaw)*cos(a),target+distance*sin(a),distance*cos(yaw)*cos(a),0,target,0,0,1,0);
}
static void stars(void){
 glDisable(GL_LIGHTING);glPointSize(1.5f);glBegin(GL_POINTS);
 unsigned int seed=27;for(int i=0;i<1400;i++){seed=1664525u*seed+1013904223u;float a=(seed%10000)/10000.f*2*PI;seed=1664525u*seed+1013904223u;float y=(seed%10000)/5000.f-1;float r=sqrtf(fmaxf(0,1-y*y));float c=.35f+.5f*(seed%101)/100.f;glColor3f(c,c,c*.95f);glVertex3f(65*r*cosf(a),65*y,65*r*sinf(a));}glEnd();
}
static void orbit(void){
 stars();glDisable(GL_LIGHTING);ball(0,0,0,1.05,1,.65,.16);
 GLfloat light[]={0,0,0,1},ambient[]={.13,.13,.16,1},diffuse[]={1,1,.92,1};
 glLightfv(GL_LIGHT0,GL_POSITION,light);glLightfv(GL_LIGHT0,GL_AMBIENT,ambient);glLightfv(GL_LIGHT0,GL_DIFFUSE,diffuse);glEnable(GL_LIGHT0);
 const float colors[6][3]={{.55,.48,.42},{.8,.57,.28},{.12,.42,.8},{.72,.24,.12},{.76,.56,.38},{.75,.68,.48}};
 for(int i=0;i<6;i++){
 float r=2.2f+i*1.35f,a=t*.95f*sqrtf(mass)/powf(r/2,1.5f)+i*2.4f,x=r*cosf(a),z=r*sinf(a);
 glDisable(GL_LIGHTING);glColor3f(.15,.27,.39);glBegin(GL_LINE_LOOP);for(int j=0;j<180;j++){float q=j*2*PI/180;glVertex3f(r*cosf(q),0,r*sinf(q));}glEnd();
 glEnable(GL_LIGHTING);ball(x,0,z,.23f+i*.055f,colors[i][0],colors[i][1],colors[i][2]);
 if(i==2){float q=t*2.2f;ball(x+.72f*cosf(q),.08f,z+.72f*sinf(q),.11,.66,.65,.62);}
 if(i==5){glDisable(GL_LIGHTING);glColor3f(.62,.54,.39);glBegin(GL_QUAD_STRIP);for(int j=0;j<=120;j++){float q=j*2*PI/120;glVertex3f(x+.61f*cosf(q),.03,z+.61f*sinf(q));glVertex3f(x+.83f*cosf(q),.03,z+.83f*sinf(q));}glEnd();}
 }glDisable(GL_LIGHTING);
}
// Illustrative softened potential height field, not a GR embedding.
static float height(float x,float z){return -3.2f*mass/sqrtf(x*x+z*z+1.2f);}
static void vertex(float x,float z){float r=sqrtf(x*x+z*z),k=clamp(r/7,0,1);glColor3f(.10f+.19f*(1-k),.15f+.15f*k,.22f+.24f*k);glVertex3f(x,height(x,z),z);}
static void well(void){
 stars();const int N=96;const float step=16.f/N;
 glEnable(GL_POLYGON_OFFSET_FILL);glPolygonOffset(1,1);
 for(int i=0;i<N;i++){glBegin(GL_TRIANGLE_STRIP);for(int j=0;j<=N;j++){float x=-8+j*step,z=-8+i*step;vertex(x,z);vertex(x,z+step);}glEnd();}
 glDisable(GL_POLYGON_OFFSET_FILL);glColor3f(.24,.69,.88);glLineWidth(1);
 for(int i=0;i<=32;i++){float q=-8+i*.5f;glBegin(GL_LINE_STRIP);for(int j=0;j<=N;j++){float x=-8+j*step;glVertex3f(x,height(x,q)+.012f,q);}glEnd();glBegin(GL_LINE_STRIP);for(int j=0;j<=N;j++){float z=-8+j*step;glVertex3f(q,height(q,z)+.012f,z);}glEnd();}
 float a=t*.55f*sqrtf(mass),x=3.5f*cosf(a),z=3.5f*sinf(a);ball(x,height(x,z)+.22f,z,.22f,1,.65,.22);
 ball(0,height(0,0)+.55f,0,.55f,.08,.08,.12);
}
static void rect(int x,int y,int w,int h){glBegin(GL_QUADS);glVertex2i(x,y);glVertex2i(x+w,y);glVertex2i(x+w,y+h);glVertex2i(x,y+h);glEnd();}
static void text(int x,int y,const char*s){glRasterPos2i(x,y);while(*s)glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12,*s++);}
static void display(void){
 int p=panel(),vw=W-p;if(vw<1)vw=1;glClearColor(.008,.012,.025,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);glViewport(0,0,vw,H);
 if(mode==0){glDisable(GL_DEPTH_TEST);glUseProgram(prog);glUniform2f(glGetUniformLocation(prog,"res"),vw,H);uf("time",t);uf("mass",mass);uf("tilt",tilt);uf("yaw",yaw);uf("zoom",zoom);glBegin(GL_QUADS);glVertex2f(-1,-1);glVertex2f(1,-1);glVertex2f(1,1);glVertex2f(-1,1);glEnd();glUseProgram(0);}
 else{if(depth)glEnable(GL_DEPTH_TEST);else glDisable(GL_DEPTH_TEST);camera(vw,mode==2?-1:0,mode==2?31:34);glPolygonMode(GL_FRONT_AND_BACK,wire?GL_LINE:GL_FILL);if(mode==1)orbit();else well();glPolygonMode(GL_FRONT_AND_BACK,GL_FILL);}
 glDisable(GL_DEPTH_TEST);glDisable(GL_LIGHTING);glViewport(0,0,W,H);glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,W,H,0,-1,1);glMatrixMode(GL_MODELVIEW);glLoadIdentity();
 glColor3f(.035,.05,.08);rect(vw,0,p,H);glColor3f(.92,.74,.43);text(vw+18,36,"INTERSTELLAR / 03");
 const char* names[]={"Black hole","Orbital laboratory","Curvature mesh"};for(int i=0;i<3;i++){glColor3f(mode==i?.25:.08,mode==i?.17:.11,.15);rect(vw+12,90+i*42,p-24,34);glColor3f(.9,.92,.95);text(vw+23,113+i*42,names[i]);}
 char b[100];snprintf(b,sizeof b,"Mass %.2f",mass);text(vw+18,255,b);glColor3f(.18,.22,.28);rect(vw+18,270,p-36,8);glColor3f(.92,.62,.25);rect(vw+18,270,(int)((p-36)*(mass-.3)/2.7),8);
 glColor3f(.8,.85,.9);snprintf(b,sizeof b,"Time scale %.1fx",speed);text(vw+18,320,b);text(vw+18,350,paused?"SPACE Resume":"SPACE Pause");text(vw+18,375,"Drag: rotate | Wheel: zoom");text(vw+18,400,"+/- mass | [ ] speed");text(vw+18,425,"W wireframe | Z depth");text(vw+18,450,"R reset | ESC exit");snprintf(b,sizeof b,"FPS %d | t %.1fs",fps,t);text(vw+18,480,b);text(vw+18,H-20,"Illustrative physics / OpenGL");
 glutSwapBuffers();frames++;int now=glutGet(GLUT_ELAPSED_TIME);if(now-stamp>=1000){fps=(int)(frames*1000.f/(now-stamp));frames=0;stamp=now;}
}
static void reshape(int w,int h){W=w;H=h?h:1;}
static void key(unsigned char k,int x,int y){(void)x;(void)y;switch(k){case 27:exit(0);case '1':case '2':case '3':mode=k-'1';break;case ' ':paused=!paused;break;case '+':case '=':mass=clamp(mass+.1,.3,3);break;case '-':mass=clamp(mass-.1,.3,3);break;case '[':speed=clamp(speed-.2,.1,5);break;case ']':speed=clamp(speed+.2,.1,5);break;case 'w':wire=!wire;break;case 'z':depth=!depth;break;case 'r':mass=speed=1;zoom=1.35;tilt=.13;yaw=t=0;break;}glutPostRedisplay();}
static void mouse(int b,int state,int x,int y){int p=panel(),vw=W-p;if(state==GLUT_UP){drag=0;return;}if(x>=vw){if(b==0&&y>=90&&y<216)mode=(y-90)/42;if(b==0&&y>=255&&y<=290)mass=.3+2.7*clamp((float)(x-vw-18)/(p-36),0,1);return;}if(b==3)zoom=clamp(zoom*1.1,.45,3);else if(b==4)zoom=clamp(zoom/1.1,.45,3);else if(b==0){drag=1;lx=x;ly=y;}}
static void motion(int x,int y){if(drag){tilt=clamp(tilt+(y-ly)*.006,.07,1.45);yaw+=(x-lx)*.006;lx=x;ly=y;}}
static void timer(int n){(void)n;int now=glutGet(GLUT_ELAPSED_TIME);if(!paused)t+=fmaxf(0,(now-prev)*.001f)*speed;prev=now;glutPostRedisplay();glutTimerFunc(16,timer,0);}
int main(int argc,char**argv){glutInit(&argc,argv);glutInitDisplayMode(GLUT_DOUBLE|GLUT_RGBA|GLUT_DEPTH);glutInitWindowSize(W,H);glutCreateWindow("Interstellar | Gravity Laboratory");init();glutDisplayFunc(display);glutReshapeFunc(reshape);glutKeyboardFunc(key);glutMouseFunc(mouse);glutMotionFunc(motion);prev=stamp=glutGet(GLUT_ELAPSED_TIME);glutTimerFunc(16,timer,0);glutMainLoop();return 0;}
