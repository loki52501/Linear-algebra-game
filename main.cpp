#include "linmath.h"
#include "raylib.h"
#include <cstring>
#include <cstdio>
#include <cmath>
#include <vector>

// ============================================================================
// SCREEN & LAYOUT
// ============================================================================
int g_sw = 1280, g_sh = 800;
const int PW = 460;
float g_scale = 60;
int g_gx = 0, g_gy = 0;
void Recalc() {
    g_sw = GetScreenWidth(); g_sh = GetScreenHeight();
    g_gx = (g_sw - PW) / 2; g_gy = g_sh / 2;
    g_scale = fminf(g_sw, g_sh) / 22.0f;
}

// ============================================================================
// COLORS
// ============================================================================
const Color C_BG={18,18,28,255},C_GRID={55,55,65,255},C_AXES={170,170,170,255};
const Color C_I={255,70,70,255},C_J={70,255,70,255},C_SHAPE={80,200,255,255};
const Color C_TGT={255,100,200,255},C_TGTG={255,100,200,60},C_DET={255,230,80,70};
const Color C_PANEL={28,28,38,255},C_TEXT={220,220,220,255},C_HL={100,160,255,255};
const Color C_OK={80,255,120,255},C_WARN={255,200,60,255},C_BTN={55,55,70,255};
const Color C_BTNH={75,75,95,255},C_BTNA={90,140,240,255},C_BTNO={60,140,80,255};
const Color C_ORG={255,200,50,255},C_PNK={255,120,200,255},C_PURP={180,100,255,255};
const Color C_TEAL={60,220,200,255},C_GOLD={255,220,100,255};

// ============================================================================
// TRANSFORM MODES
// ============================================================================
enum TM {TM_ID=0,TM_SCALE,TM_ROT,TM_SHEARX,TM_SHEARY,TM_REFX,TM_REFY,TM_REFO,TM_REFYX,TM_TRANS,TM_PROJX,TM_PROJY,TM_CUSTOM,TM_N};
const char* TMN[TM_N]={"1.Identity","2.Scale","3.Rotate","4.ShearX","5.ShearY","6.ReflectX","7.ReflectY","8.ReflectOrigin","9.ReflectYX","T.Translate","P.ProjectX","O.ProjectY","C.Custom"};
const char* TMD[TM_N]={
    "Identity: no change.","Scale: stretch/shrink axes.","Rotation: rotate around origin.","ShearX: push horizontally.","ShearY: push vertically.","ReflectX: flip across X axis.","ReflectY: flip across Y axis.","ReflectOrigin: both negate.","ReflectYX: swap X and Y.","Translation: 3x3 affine matrix.","ProjectX: collapse to X axis.","ProjectY: collapse to Y axis.","Custom: edit entries directly."
};

// ============================================================================
// SHAPES
// ============================================================================
const float SP[][2]={{-1,0},{1,0},{1,0},{1,1.5f},{1,1.5f},{-1,1.5f},{-1,1.5f},{-1,0},{-0.3f,0},{-0.3f,0.8f},{-0.3f,0.8f},{0.3f,0.8f},{0.3f,0.8f},{0.3f,0},{-1.2f,1.5f},{0,2.8f},{0,2.8f},{1.2f,1.5f},{0.6f,2.2f},{0.6f,3.0f},{0.6f,3.0f},{0.85f,3.0f},{0.85f,3.0f},{0.85f,2.35f}};
const int SC=12;
const float CP[][2]={{-1.2f,0},{1.2f,0},{1.2f,0},{1.2f,0.6f},{1.2f,0.6f},{0.4f,0.6f},{0.4f,0.6f},{0.2f,1.0f},{0.2f,1.0f},{-0.6f,1.0f},{-0.6f,1.0f},{-0.8f,0.6f},{-0.8f,0.6f},{-1.2f,0.6f},{-1.2f,0.6f},{-1.2f,0},{0.8f,0.2f},{1.0f,0.2f},{1.0f,0.2f},{1.0f,0.4f},{1.0f,0.4f},{0.8f,0.4f},{0.8f,0.4f},{0.8f,0.2f}};
const int CC=12;

// ============================================================================
// APP MODES
// ============================================================================
enum AM {AM_MENU=0,AM_FREE,AM_PUZZLE,AM_LESSON,AM_RACE,AM_QUIZ,AM_ANTISOL,AM_N};
enum ST {ST_HOUSE=0,ST_CAR};

// ============================================================================
// PUZZLES
// ============================================================================
struct Puzzle { const char* title,*story,*hint,*obj; Mat3 target; TM allow[5]; bool compose; ST shape; float tol; };
const int MAX_LVL=10;
Puzzle g_lvls[MAX_LVL]={
    {"Level 1: The Getaway","Drive your getaway car from the hideout to the pickup spot.","Use Translation mode. Move the car so its center reaches (3, 2).","Translate the car to position (3, 2)",Mat3::Translate(3,2),{TM_TRANS,(TM)-1},false,ST_CAR,0.3f},
    {"Level 2: Parallel Parking","The street is packed! Rotate your car 90 degrees and park at (2, 3).","First rotate 90 degrees, then translate to (2, 3). Enable Compose mode!","Rotate 90 deg, then move to (2, 3)",Mat3::Translate(2,3)*Mat3::Rotate(90),{TM_ROT,TM_TRANS,(TM)-1},true,ST_CAR,0.3f},
    {"Level 3: The Narrow Alley","The alley is too narrow for your car! Squeeze through by scaling down.","Use Scale mode. Shrink the X-axis to about 0.5 to fit.","Scale X to 0.5 to fit through the gate",Mat3::Scale(0.5f,1),{TM_SCALE,(TM)-1},false,ST_CAR,0.3f},
    {"Level 4: The Ladder","You need to lean a ladder against the 2nd-floor window. The window is 1 unit to the right and 2 units up.","Use Shear X. Shear by 1.0 makes a 45 degree lean.","Shear X by 1.0 to reach the window",Mat3::ShearX(1),{TM_SHEARX,(TM)-1},false,ST_HOUSE,0.4f},
    {"Level 5: Secret Passage","The secret tunnel is angled at 45 degrees. Align yourself with it.","Use Rotation mode. Set angle to 45 degrees.","Rotate by 45 degrees to enter the tunnel",Mat3::Rotate(45),{TM_ROT,(TM)-1},false,ST_CAR,0.3f},
    {"Level 6: Mirror Vault","The vault is on the opposite side! Reflect across the Y-axis and move to (-3, 1).","Reflect Y first, then Translate. Enable Compose mode!","Reflect Y, then translate to (-3, 1)",Mat3::Translate(-3,1)*Mat3::ReflectY(),{TM_REFY,TM_TRANS,(TM)-1},true,ST_CAR,0.3f},
    {"Level 7: Bridge the Gap","The rooftop bridge collapsed! Stretch across by scaling.","Scale X by 2.0 to bridge the gap.","Scale X by 2.0 to bridge the rooftops",Mat3::Scale(2,1),{TM_SCALE,(TM)-1},false,ST_HOUSE,0.4f},
    {"Level 8: The Master Key","The vault keyhole is small and rotated. Scale to 0.6 and rotate 60 degrees.","Compose mode! Scale first, then rotate.","Scale 0.6, then rotate 60 degrees",Mat3::Rotate(60)*Mat3::Scale(0.6f,0.6f),{TM_SCALE,TM_ROT,(TM)-1},true,ST_CAR,0.3f},
    {"Level 9: Laser Grid","Lasers block the hallway! Flatten yourself to slide under them.","Project onto the X-axis (collapse Y to zero).","Project onto X-axis to slide under lasers",Mat3::ProjectionX(),{TM_PROJX,(TM)-1},false,ST_CAR,0.3f},
    {"Level 10: The Grand Heist","The ultimate challenge! Rotate 30, scale X=1.5, shear X=0.5, and move to (2, 1).","Enable Compose. Apply in order: Rotate -> Scale -> Shear -> Translate.","Compose: Rotate30, ScaleX1.5, ShearX0.5, Move(2,1)",Mat3::Translate(2,1)*Mat3::ShearX(0.5f)*Mat3::Scale(1.5f,1)*Mat3::Rotate(30),{TM_ROT,TM_SCALE,TM_SHEARX,TM_TRANS,(TM)-1},true,ST_HOUSE,0.5f}
};

// ============================================================================
// LESSONS
// ============================================================================
enum LT {LT_NONE=0,LT_DET,LT_DOT,LT_PROJ,LT_INV,LT_EIGEN,LT_CRAMER,LT_SPACES,LT_BASIS,LT_COUNT};
const char* LTN[LT_COUNT]={"Back","1.Determinant","2.Dot Product","3.Projection","4.Inverse Matrix","5.Eigenvectors","6.Cramer's Rule","7.Column & Null Space","8.Basis Change"};

// ============================================================================
// QUIZ DATA
// ============================================================================
struct QuizQ { const char* q; bool ans; const char* explain; };
const int MAX_QUIZ=8;
QuizQ g_quiz[MAX_QUIZ]={
    {"True or False: A 2x2 matrix can slide a square 5 units to the right.",false,"FALSE! A 2x2 matrix is a LINEAR transform. Linear transforms must keep the origin fixed (f(0)=0). To slide, you need a 3x3 AFFINE matrix with a translation column."},
    {"Which transformation has determinant = 0?",false,"PROJECTION! When you project onto a line, area collapses to zero. The determinant measures area scaling, so det=0 means information is destroyed."},
    {"Which preserves area but distorts shape?",false,"SHEAR! Shear has det=1, so area stays the same. But shapes get slanted and angles change. Try Shear X and watch the house lean!"},
    {"True or False: Matrix multiplication is commutative (A*B = B*A).",false,"FALSE! Order matters! Try Compose mode: Scale then Rotate gives a different result than Rotate then Scale."},
    {"If det < 0, what happened?",false,"ORIENTATION FLIPPED! A negative determinant means the transform acts like a mirror. The shape is reflected, not just rotated or scaled."},
    {"True or False: Every matrix has an inverse.",false,"FALSE! Only matrices with det != 0 have inverses. If det=0 (projection), information is lost forever and you cannot undo the transform."},
    {"What does the first COLUMN of a transformation matrix tell you?",false,"Where i-hat (1,0) lands! The columns of a matrix ARE the transformed basis vectors. Know the columns, know everything."},
    {"True or False: Eigenvectors always rotate when a matrix is applied.",false,"FALSE! Eigenvectors are the SPECIAL directions that ONLY SCALE — they never rotate. They stay on their own line, just getting longer or shorter."}
};

// ============================================================================
// REAL-WORLD CONNECTIONS
// ============================================================================
const char* RealWorld(int lvl) {
    const char* rw[MAX_LVL]={
        "GPS navigation, character movement in games, robot path planning",
        "Robotic arms, parallel parking assist, CNC machine positioning",
        "Image zoom, microscopy, resizing photos, map scaling",
        "Italic fonts, deskewing scanned documents, architectural drafting",
        "Image rotation in Photoshop, drone heading control, game steering",
        "Mirror symmetry in physics, CT scans, reflection mapping in games",
        "Aspect ratio correction, screen rotation, anamorphic lenses",
        "Camera zoom-and-pan, drone stabilization, autofocus systems",
        "Shadows, 3D-to-2D rendering, PCA in machine learning, data compression",
        "Every neural network layer, every GPU frame, every Photoshop action"
    };
    return rw[lvl];
}

// ============================================================================
// GLOBAL STATE
// ============================================================================
AM g_app=AM_MENU;
TM g_tm=TM_ID;
float g_p1=0,g_p2=0;
Mat3 g_cur,g_tgt,g_start;
float g_at=1,g_as=3.5f;
bool g_sd=true,g_sg=true,g_showCoords=true,g_comp=false;
Mat3 g_cbase;
int g_cr=0,g_cc=0,g_lvl=0;
bool g_won=false;
float g_wt=0;
bool g_hint=false;

// Lesson state
LT g_lesson=LT_NONE;
float g_lp=0;
Vec2 g_va(3,1),g_vb(1,2);
Mat3 g_lmat;
bool g_lshowInv=false;
bool g_lshowEigVec[2]={true,true};

// Tooltip system
char g_tip[256];
float g_tipT=0;

// Animation system
float g_detFlash=0;
float g_lastDet=1;

// Basis trails
struct Trail { Vec2 i,j; };
std::vector<Trail> g_trails;
float g_trailTimer=0;

// Post-game "Why?" panel
bool g_showWhy=false;

// Composition visualizer
int g_compStep=0;
Mat3 g_compSteps[4];
bool g_showComposeVis=false;

// Coordinate race
float g_raceT=0;
bool g_raceRunning=false;
Vec2 g_racePt(2,1.5f);

// Quiz
int g_qidx=0;
int g_qcorrect=0;
bool g_qanswered=false;
bool g_qlastCorrect=false;

// Anti-solution demo
TM g_antiTm=TM_ID;
float g_antiParam=0;
Mat3 g_antiMat;
bool g_showAnti=false;

// ============================================================================
// HELPERS
// ============================================================================
Vec2 TS(float x,float y,const Mat3& m){Vec2 v=m.TransformPoint(x,y);return Vec2(g_gx+v.x*g_scale,g_gy-v.y*g_scale);}
Vec2 TSR(float x,float y){return Vec2(g_gx+x*g_scale,g_gy-y*g_scale);}

void SetTip(const char* t){strncpy(g_tip,t,255);g_tip[255]='\0';g_tipT=3.0f;}
void DrawTip(){
    if(g_tipT<=0)return; g_tipT-=GetFrameTime();
    Vector2 mo=GetMousePosition();
    int tw=MeasureText(g_tip,14);
    int tx=(int)mo.x+15,ty=(int)mo.y+15;
    if(tx+tw+10>g_sw-PW)tx=(int)mo.x-tw-15;
    if(ty+30>g_sh)ty=(int)mo.y-35;
    DrawRectangle(tx-4,ty-4,tw+12,24,{0,0,0,220});
    DrawRectangleLines(tx-4,ty-4,tw+12,24,C_HL);
    DrawText(g_tip,tx,ty,14,C_GOLD);
}

void DrawGrid(const Mat3& mat){
    int extX=(int)(g_sw/g_scale)+12,extY=(int)(g_sh/g_scale)+8;
    if(g_sg){
        for(int i=-extX;i<=extX;++i){Vec2 a=TSR(i,-extY),b=TSR(i,extY);DrawLine((int)a.x,(int)a.y,(int)b.x,(int)b.y,{C_GRID.r,C_GRID.g,C_GRID.b,40});}
        for(int i=-extY;i<=extY;++i){Vec2 a=TSR(-extX,i),b=TSR(extX,i);DrawLine((int)a.x,(int)a.y,(int)b.x,(int)b.y,{C_GRID.r,C_GRID.g,C_GRID.b,40});}
    }
    for(int i=-extX;i<=extX;++i){Vec2 a=TS(i,-extY,mat),b=TS(i,extY,mat);DrawLine((int)a.x,(int)a.y,(int)b.x,(int)b.y,(i==0)?C_AXES:C_GRID);}
    for(int i=-extY;i<=extY;++i){Vec2 a=TS(-extX,i,mat),b=TS(extX,i,mat);DrawLine((int)a.x,(int)a.y,(int)b.x,(int)b.y,(i==0)?C_AXES:C_GRID);}
}

void DrawArrow(Vec2 f,Vec2 t,Color c,float th){
    DrawLineEx({f.x,f.y},{t.x,t.y},th,c);
    float dx=t.x-f.x,dy=t.y-f.y,len=sqrtf(dx*dx+dy*dy);
    if(len<8)return; dx/=len; dy/=len; float nx=-dy,ny=dx;
    Vector2 p1={t.x-12*dx+7*nx,t.y-12*dy+7*ny};
    Vector2 p2={t.x-12*dx-7*nx,t.y-12*dy-7*ny};
    DrawTriangle({t.x,t.y},p1,p2,c);
}

void DrawBasis(const Mat3& m){
    Vec2 o=TS(0,0,m),i=TS(1,0,m),j=TS(0,1,m);
    DrawArrow(o,i,C_I,3.5f); DrawArrow(o,j,C_J,3.5f);
    DrawText("i",(int)i.x+8,(int)i.y-8,20,C_I);
    DrawText("j",(int)j.x+8,(int)j.y-8,20,C_J);
    if(g_showCoords){
        Vec2 vi=m.TransformVector(1,0),vj=m.TransformVector(0,1);
        char b[64]; sprintf(b,"(%.2f,%.2f)",vi.x,vi.y);
        DrawText(b,(int)i.x+8,(int)i.y+8,15,C_I);
        sprintf(b,"(%.2f,%.2f)",vj.x,vj.y);
        DrawText(b,(int)j.x+8,(int)j.y+8,15,C_J);
    }
}

void DrawTrails(){
    if(g_trails.empty())return;
    int n=(int)g_trails.size();
    for(int k=0;k<n-1;++k){
        float a=(float)k/(n-1);
        Vec2 a1=TS(g_trails[k].i.x,g_trails[k].i.y,Mat3::Identity());
        Vec2 a2=TS(g_trails[k+1].i.x,g_trails[k+1].i.y,Mat3::Identity());
        Vec2 b1=TS(g_trails[k].j.x,g_trails[k].j.y,Mat3::Identity());
        Vec2 b2=TS(g_trails[k+1].j.x,g_trails[k+1].j.y,Mat3::Identity());
        DrawLineEx({a1.x,a1.y},{a2.x,a2.y},2.0f,{C_I.r,C_I.g,C_I.b,(unsigned char)(60*a)});
        DrawLineEx({b1.x,b1.y},{b2.x,b2.y},2.0f,{C_J.r,C_J.g,C_J.b,(unsigned char)(60*a)});
    }
}

void UpdateTrails(){
    g_trailTimer+=GetFrameTime();
    if(g_trailTimer>0.1f){
        g_trailTimer=0;
        Vec2 i=g_cur.TransformVector(1,0);
        Vec2 j=g_cur.TransformVector(0,1);
        g_trails.push_back({i,j});
        if(g_trails.size()>60)g_trails.erase(g_trails.begin());
    }
}

void DrawShapeG(const Mat3& m,const float p[][2],int n,Color c,float th){
    for(int i=0;i<n;++i){
        Vec2 a=TS(p[i*2][0],p[i*2][1],m);
        Vec2 b=TS(p[i*2+1][0],p[i*2+1][1],m);
        DrawLineEx({a.x,a.y},{b.x,b.y},th,c);
    }
}
void DrawShape(const Mat3& m){if(g_app==AM_PUZZLE&&g_lvls[g_lvl].shape==ST_CAR)DrawShapeG(m,CP,CC,C_SHAPE,2.5f);else DrawShapeG(m,SP,SC,C_SHAPE,2.5f);}
void DrawTgt(const Mat3& m){if(g_app!=AM_PUZZLE)return;if(g_lvls[g_lvl].shape==ST_CAR)DrawShapeG(m,CP,CC,C_TGTG,2);else DrawShapeG(m,SP,SC,C_TGTG,2);}

void DrawDet(const Mat3& m){
    if(!g_sd)return;
    Vec2 o=TS(0,0,m),i=TS(1,0,m),j=TS(0,1,m),ij=TS(1,1,m);
    DrawTriangle({o.x,o.y},{i.x,i.y},{ij.x,ij.y},C_DET);
    DrawTriangle({o.x,o.y},{ij.x,ij.y},{j.x,j.y},C_DET);
    float det=m.Determinant2x2();
    // Flash animation on sign change or near-zero
    if((det>0&&g_lastDet<0)||(det<0&&g_lastDet>0)||(fabsf(det)<0.01f&&fabsf(g_lastDet)>0.1f))g_detFlash=1.0f;
    g_lastDet=det;
    if(g_detFlash>0){
        g_detFlash-=GetFrameTime()*2;
        unsigned char a=(unsigned char)(120*(g_detFlash>0?g_detFlash:0));
        DrawRectangle(0,0,g_sw,g_sh,{255,255,0,a});
    }
    char b[64]; sprintf(b,"det=%.3f",det);
    int tw=MeasureText(b,18);
    Color tc={255,255,100,255};
    if(fabsf(det)<0.001f)tc={255,80,80,255};
    else if(det<0)tc={255,150,150,255};
    DrawText(b,(int)(o.x+(i.x-o.x+j.x-o.x)/2-tw/2),(int)(o.y+(i.y-o.y+j.y-o.y)/2-9),18,tc);
    if(fabsf(det)<0.001f){
        const char* warn="COLLAPSE! 2D -> 1D. Non-invertible!";
        int ww=MeasureText(warn,20);
        DrawText(warn,g_sw/2-ww/2,g_sh/2-40,20,{255,80,80,255});
    }else if(det<0){
        const char* warn="ORIENTATION FLIPPED (mirror image)";
        int ww=MeasureText(warn,20);
        DrawText(warn,g_sw/2-ww/2,g_sh/2-40,20,{255,150,150,255});
    }
}

void DrawMouse(const Mat3& m){
    Vector2 mo=GetMousePosition();
    if(mo.x>g_sw-PW)return;
    float gx=(mo.x-g_gx)/g_scale,gy=-(mo.y-g_gy)/g_scale;
    Vec2 tr=m.TransformPoint(gx,gy),ts=TS(gx,gy,m);
    DrawCircle((int)mo.x,(int)mo.y,5,C_ORG);
    DrawCircle((int)ts.x,(int)ts.y,5,C_PNK);
    DrawLineEx(mo,{ts.x,ts.y},1.5f,{255,255,255,80});
    char b[128]; sprintf(b,"(%.2f,%.2f)->(%.2f,%.2f)",gx,gy,tr.x,tr.y);
    DrawText(b,(int)mo.x+12,(int)mo.y-12,15,C_PNK);
}

// ============================================================================
// UI HELPERS
// ============================================================================
bool Btn(int x,int y,int w,int h,const char* t,bool act,Color ac=C_BTNA){
    Vector2 mo=GetMousePosition();
    bool hov=mo.x>=x&&mo.x<=x+w&&mo.y>=y&&mo.y<=y+h;
    bool clk=hov&&IsMouseButtonPressed(MOUSE_LEFT_BUTTON);
    Color c=act?ac:(hov?C_BTNH:C_BTN);
    DrawRectangle(x,y,w,h,c);
    DrawRectangleLines(x,y,w,h,{90,90,110,255});
    int tw=MeasureText(t,16);
    DrawText(t,x+(w-tw)/2,y+(h-16)/2,16,C_TEXT);
    return clk;
}

int TxtBox(int x,int y,int w,const char* t,int fs,Color c,int mc){
    int len=(int)strlen(t),ls=0,ly=y,lh=fs+4;
    while(ls<len){
        int ll=0,bst=0;
        while(ls+ll<len&&ll<mc){if(t[ls+ll]==' '||t[ls+ll]=='\n')bst=ll;if(t[ls+ll]=='\n'){bst=ll;break;}ll++;}
        if(ls+ll<len&&bst>0&&t[ls+ll]!='\n')ll=bst;
        char ln[128]; int n=ll; if(n>127)n=127; strncpy(ln,t+ls,n); ln[n]='\0';
        DrawText(ln,x,ly,fs,c); ly+=lh; ls+=ll;
        while(ls<len&&(t[ls]==' '||t[ls]=='\n'))ls++;
    }
    return ly;
}

// ============================================================================
// MATRIX PANEL WITH HOVER NARRATION
// ============================================================================
void DrawMP(const Mat3& m,int px,int py){
    DrawRectangle(px,py,PW,g_sh,C_PANEL);
    DrawLine(px,0,px,g_sh,{50,50,60,255});
    int mx=px+14,my=py+12;
    DrawText("Transformation Matrix",mx,my,20,C_HL); my+=30;

    char b[64];
    int cw=82,ch=26,mtx=mx+6,mty=my;
    DrawRectangle(mtx,mty,3,ch*3+8,C_TEXT);
    DrawRectangle(mtx+cw*3+14,mty,3,ch*3+8,C_TEXT);

    // Hover detection for each cell
    Vector2 mo=GetMousePosition();
    int hoverCell=-1;
    for(int r=0;r<3;++r)for(int c=0;c<3;++c){
        int cx=mtx+8+c*cw, cy=mty+2+r*ch, cw2=cw-6, ch2=ch-2;
        if(mo.x>=cx&&mo.x<=cx+cw2&&mo.y>=cy&&mo.y<=cy+ch2)hoverCell=r*3+c;
    }

    for(int r=0;r<3;++r)for(int c=0;c<3;++c){
        sprintf(b,"%.2f",m.m[r][c]);
        int tw=MeasureText(b,18);
        Color col=C_TEXT;
        if(g_tm==TM_CUSTOM&&r==g_cr&&c==g_cc){
            DrawRectangle(mtx+8+c*cw-2,mty+2+r*ch-1,cw-6,ch-2,{80,100,150,255});
            col={255,255,100,255};
        }
        if(hoverCell==r*3+c){
            DrawRectangle(mtx+8+c*cw-2,mty+2+r*ch-1,cw-6,ch-2,{100,100,120,255});
        }
        DrawText(b,mtx+10+c*cw+(cw-tw)/2,mty+4+r*ch,18,col);
    }
    my+=ch*3+18;

    // Hover tooltips for matrix narration
    if(hoverCell>=0){
        int r=hoverCell/3,c=hoverCell%3;
        if(r==0&&c==0)SetTip("Top-left: how much of the OLD x stays in the NEW x");
        else if(r==0&&c==1)SetTip("Top-right: how much of the OLD y moves into the NEW x (shear factor)");
        else if(r==1&&c==0)SetTip("Bottom-left: how much of the OLD x moves into the NEW y (shear factor)");
        else if(r==1&&c==1)SetTip("Bottom-right: how much of the OLD y stays in the NEW y");
        else if(c==2)SetTip("Translation column: shifts everything without stretching");
        else if(r==2)SetTip("Always [0,0,1] for 2D. Keeps it an affine transform.");
    }

    DrawText(TMN[g_tm],mx,my,17,{255,200,100,255}); my+=24;
    my=TxtBox(mx,my,PW-28,TMD[g_tm],15,C_TEXT,44); my+=10;

    float det=m.Determinant2x2();
    DrawText("--- Determinant ---",mx,my,17,C_HL); my+=22;
    sprintf(b,"det = %.3f",det); DrawText(b,mx,my,17,{255,255,120,255}); my+=20;
    if(fabsf(det)<0.001f) my=TxtBox(mx,my,PW-28,"Area collapses to 0! Information is lost. This matrix is NOT invertible.",14,{255,100,100,255},46);
    else if(det<0) my=TxtBox(mx,my,PW-28,"Orientation flipped! Space is mirrored. The transform acts like a reflection.",14,{255,150,150,255},46);
    else {sprintf(b,"Area scaled by %.2fx",det); my=TxtBox(mx,my,PW-28,b,14,{150,255,150,255},46);}
    my+=8;

    if(g_tm==TM_TRANS||g_tm==TM_CUSTOM){
        my=TxtBox(mx,my,PW-28,"--- Affine 3x3 ---",16,C_HL,46);
        my=TxtBox(mx,my,PW-28,"x' = a*x + b*y + tx",14,{150,200,255,255},46);
        my=TxtBox(mx,my,PW-28,"y' = c*x + d*y + ty",14,{150,200,255,255},46);
        my+=4;
    }
    my=TxtBox(mx,my,PW-28,"--- Basis Vectors ---",16,C_HL,46);
    Vec2 i=m.TransformVector(1,0),j=m.TransformVector(0,1);
    sprintf(b,"i-hat = (%.2f, %.2f)",i.x,i.y); my=TxtBox(mx,my,PW-28,b,14,C_I,46);
    sprintf(b,"j-hat = (%.2f, %.2f)",j.x,j.y); my=TxtBox(mx,my,PW-28,b,14,C_J,46);
    my+=4;
    if(g_comp){
        my=TxtBox(mx,my,PW-28,"[COMPOSE MODE ON]",15,{255,200,50,255},46);
        my=TxtBox(mx,my,PW-28,"New transforms multiply onto current matrix. Order matters!",13,C_TEXT,48);
    }
}

// ============================================================================
// GAME LOGIC
// ============================================================================
bool Allow(TM m,const Puzzle& p){for(int i=0;i<5;++i){if(p.allow[i]==(TM)-1)break;if(p.allow[i]==m)return true;}return false;}
bool CheckWin(const Mat3& cur,const Mat3& tgt,float tol){
    const float (*p)[2]=(g_lvls[g_lvl].shape==ST_CAR)?CP:SP;
    int n=(g_lvls[g_lvl].shape==ST_CAR)?CC:SC;
    float te=0; int np=0;
    for(int i=0;i<n;++i)for(int k=0;k<2;++k){
        Vec2 vc=cur.TransformPoint(p[i*2+k][0],p[i*2+k][1]);
        Vec2 vt=tgt.TransformPoint(p[i*2+k][0],p[i*2+k][1]);
        te+=sqrtf((vc.x-vt.x)*(vc.x-vt.x)+(vc.y-vt.y)*(vc.y-vt.y)); np++;
    }
    return (te/np)<tol;
}
float GetErr(const Mat3& cur,const Mat3& tgt){
    const float (*p)[2]=(g_lvls[g_lvl].shape==ST_CAR)?CP:SP;
    int n=(g_lvls[g_lvl].shape==ST_CAR)?CC:SC;
    float te=0; int np=0;
    for(int i=0;i<n;++i)for(int k=0;k<2;++k){
        Vec2 vc=cur.TransformPoint(p[i*2+k][0],p[i*2+k][1]);
        Vec2 vt=tgt.TransformPoint(p[i*2+k][0],p[i*2+k][1]);
        te+=sqrtf((vc.x-vt.x)*(vc.x-vt.x)+(vc.y-vt.y)*(vc.y-vt.y)); np++;
    }
    return te/np;
}

void BuildTgt(){
    if(g_app==AM_PUZZLE){
        const Puzzle& p=g_lvls[g_lvl];
        if(!Allow(g_tm,p)&&g_tm!=TM_CUSTOM)g_tm=p.allow[0];
        if(!p.compose&&g_comp){g_comp=false;g_cbase=Mat3::Identity();}
    }
    Mat3 base=g_comp?g_cbase:Mat3::Identity();
    Mat3 t;
    switch(g_tm){
        case TM_ID:t=Mat3::Identity();break;
        case TM_SCALE:t=Mat3::Scale(1+g_p1,1+g_p2);break;
        case TM_ROT:t=Mat3::Rotate(g_p1*180);break;
        case TM_SHEARX:t=Mat3::ShearX(g_p1*2);break;
        case TM_SHEARY:t=Mat3::ShearY(g_p1*2);break;
        case TM_REFX:t=Mat3::ReflectX();break;
        case TM_REFY:t=Mat3::ReflectY();break;
        case TM_REFO:t=Mat3::ReflectOrigin();break;
        case TM_REFYX:t=Mat3::ReflectLineYX();break;
        case TM_TRANS:t=Mat3::Translate(g_p1*3,g_p2*3);break;
        case TM_PROJX:t=Mat3::ProjectionX();break;
        case TM_PROJY:t=Mat3::ProjectionY();break;
        case TM_CUSTOM:t=g_tgt;break;
        default:t=Mat3::Identity();
    }
    if(g_tm!=TM_CUSTOM)g_tgt=base*t;
}

void SetMode(TM m){
    if(g_tm==m)return;
    if(g_comp) g_cbase=g_cur; // Capture accumulated state before switching
    g_tm=m; g_start=g_cur; g_at=0;
    switch(m){
        case TM_SCALE:g_p1=0.5f;g_p2=0.5f;break;
        case TM_ROT:g_p1=0.5f;break;
        case TM_SHEARX:case TM_SHEARY:g_p1=0.5f;break;
        case TM_TRANS:g_p1=0.3f;g_p2=0.3f;break;
        case TM_CUSTOM:break;
        default:g_p1=0;g_p2=0;
    }
    BuildTgt();
}

void ResetLvl(){
    g_cur=g_tgt=g_start=Mat3::Identity();
    g_cbase=Mat3::Identity();
    g_comp=false; g_tm=TM_ID; g_p1=g_p2=0;
    g_at=1; g_won=false; g_wt=0; g_hint=false;
    g_showWhy=false; g_showAnti=false; g_showComposeVis=false;
    g_trails.clear();
}

void StartLvl(int lvl){
    g_lvl=lvl; g_app=AM_PUZZLE; ResetLvl();
    g_tm=g_lvls[lvl].allow[0];
    g_comp=g_lvls[lvl].compose;
    g_tgt=g_cur=Mat3::Identity();
}

// ============================================================================
// WHY PANEL (post-solve explanation)
// ============================================================================
void DrawWhyPanel(){
    const Puzzle& p=g_lvls[g_lvl];
    int w=600,h=500,x=g_sw/2-w/2,y=g_sh/2-h/2;
    DrawRectangle(0,0,g_sw,g_sh,{0,0,0,180});
    DrawRectangle(x,y,w,h,{35,35,50,255});
    DrawRectangleLines(x,y,w,h,C_HL);
    int mx=x+20,my=y+20;
    DrawText("Why did that work?",mx,my,28,C_HL); my+=40;

    char buf[512];
    // Show target matrix
    sprintf(buf,"Target matrix: [[%.2f, %.2f, %.2f], [%.2f, %.2f, %.2f]]",
        p.target.m[0][0],p.target.m[0][1],p.target.m[0][2],
        p.target.m[1][0],p.target.m[1][1],p.target.m[1][2]);
    my=TxtBox(mx,my,w-40,buf,16,C_TEXT,60);
    my+=10;

    // Geometric story
    const char* story="";
    switch(g_lvl){
        case 0: story="You used TRANSLATION. The 3rd column (tx, ty) slides every point by the same amount. The car moved because EVERY point shifted equally — the origin moved too!"; break;
        case 1: story="You composed ROTATION then TRANSLATION. First you spun the car around the origin (rotation keeps origin fixed). Then you slid it to the parking spot (translation moves everything). Order matters!"; break;
        case 2: story="You used SCALING. The diagonal entries (sx, sy) stretch each axis independently. By shrinking X to 0.5, the car became half as wide — but its height stayed the same!"; break;
        case 3: story="You used SHEAR X. The top-right entry controls horizontal push. j-hat tilted sideways while i-hat stayed fixed. The ladder reached the window because shear shifts points proportionally to their Y coordinate."; break;
        case 4: story="You used ROTATION. The matrix uses cos and sin to spin every point by the same angle. Every point traces a circular arc around the origin."; break;
        case 5: story="You composed REFLECTION then TRANSLATION. Reflection flips orientation (det = -1). The car became a mirror image of itself, then you slid it to the vault."; break;
        case 6: story="You used SCALE X. The first diagonal entry stretched the X-axis by 2.0. Points with larger X values moved twice as far — that's why the bridge reached the other side!"; break;
        case 7: story="You composed SCALE then ROTATE. First you shrunk the key to 0.6 size. Then you spun it 60 degrees. If you reversed the order (rotate first, then scale), the result would be DIFFERENT!"; break;
        case 8: story="You used PROJECTION. The matrix collapsed the Y-axis to zero (j-hat became the zero vector). Every point lost its Y information and flattened onto the X-axis. That's why det = 0!"; break;
        case 9: story="You chained FOUR transforms: Rotate -> Scale -> Shear -> Translate. Matrix multiplication combines them into ONE matrix. But change the order, and the car lands somewhere completely different!"; break;
    }
    my=TxtBox(mx,my,w-40,story,15,C_GOLD,55);
    my+=16;

    // Common misconception
    const char* myth="";
    switch(g_lvl){
        case 0: myth="Myth: 'Scaling can slide objects.' Truth: Scaling anchors at the origin. A point at (10,0) moves to (20,0) when scaled by 2, but a point at (0,0) stays stuck. Only translation slides everything uniformly."; break;
        case 1: myth="Myth: 'Order doesn't matter.' Truth: Rotate then Translate is NOT the same as Translate then Rotate! Try it in Compose mode and watch the car land in different spots."; break;
        case 2: myth="Myth: 'Scaling changes area equally in all directions.' Truth: Scale X=0.5 and Scale Y=1 means area halves. The determinant = 0.5 * 1 = 0.5."; break;
        case 3: myth="Myth: 'Shear is just a tilted rotation.' Truth: Shear preserves AREA (det=1) but rotation does too! Yet shear keeps one axis fixed while rotation moves everything."; break;
        case 4: myth="Myth: 'Rotation changes distances between points.' Truth: Rotation is a RIGID motion. Distances and angles stay the same — only orientation changes."; break;
        case 5: myth="Myth: 'Reflection is the same as 180-degree rotation.' Truth: Reflection has det=-1. 180-degree rotation has det=1. One flips like a mirror; the other spins like a coin."; break;
        case 6: myth="Myth: 'Non-uniform scale is just stretching.' Truth: It also changes angles! A square becomes a rectangle, but a circle becomes an ellipse."; break;
        case 7: myth="Myth: 'Scale and rotate commute.' Truth: Scale then Rotate gives a different matrix than Rotate then Scale. The car's proportions change differently!"; break;
        case 8: myth="Myth: 'Projection is reversible.' Truth: Once you project, information is GONE. Many points collapse to the same place. You cannot un-flatten!"; break;
        case 9: myth="Myth: 'Complex transforms need complex math.' Truth: Matrix multiplication handles it all. Four transforms = one 3x3 matrix. That's why GPUs are so fast!"; break;
    }
    my=TxtBox(mx,my,w-40,myth,14,C_OK,55);
    my+=16;

    // Real-world connection
    sprintf(buf,"Where this shows up: %s",RealWorld(g_lvl));
    my=TxtBox(mx,my,w-40,buf,14,C_TEAL,55);

    if(Btn(x+w/2-80,y+h-50,160,36,"Close",false)) g_showWhy=false;
}

// ============================================================================
// ANTI-SOLUTION DEMO
// ============================================================================
void DrawAntiSolution(){
    const Puzzle& p=g_lvls[g_lvl];
    int w=700,h=420,x=g_sw/2-w/2,y=g_sh/2-h/2;
    DrawRectangle(0,0,g_sw,g_sh,{0,0,0,180});
    DrawRectangle(x,y,w,h,{50,30,30,255});
    DrawRectangleLines(x,y,w,h,C_WARN);
    int mx=x+20,my=y+20;
    DrawText("Anti-Solution: What goes WRONG",mx,my,26,C_WARN); my+=36;

    const char* anti="";
    switch(g_lvl){
        case 0: anti="You tried to use SCALING instead of TRANSLATION. Watch: the car at (2,3) goes to (4,6) when scaled by 2, but the car at the ORIGIN stays stuck! Scaling can't slide objects uniformly because it's anchored at (0,0). Only translation moves every point by the same amount."; break;
        case 1: anti="You tried to TRANSLATE before ROTATING. The car slides to (2,3) first, THEN spins around the origin — landing in a completely different spot than Rotate-then-Translate! Order matters because matrix multiplication is NOT commutative."; break;
        case 2: anti="You tried SHEAR instead of SCALING. Shear tilts the car diagonally — it doesn't make it narrower! The door becomes a parallelogram. The car still doesn't fit through the narrow gate."; break;
        case 3: anti="You tried ROTATION instead of SHEAR. Rotation spins the ladder around the origin — the top of the ladder traces a circular arc, never reaching the window directly above! Shear is the only transform that creates a straight lean."; break;
        case 4: anti="You tried SHEAR instead of ROTATION. Shear pushes the car sideways while keeping its bottom edge flat. The car enters the tunnel at the wrong angle! Only rotation aligns with the 45-degree slope."; break;
        case 5: anti="You tried ROTATION instead of REFLECTION. A 180-degree rotation spins the car around the origin, but it doesn't produce a mirror image! The car's left/right orientation stays the same. Reflection flips it like a mirror."; break;
        case 6: anti="You tried SHEAR instead of SCALING. Shear tilts the rooftop sideways — it doesn't make it longer! The bridge still doesn't reach the other side. Scaling stretches the length directly."; break;
        case 7: anti="You tried to do everything with just ROTATION. The key spins but stays full-size! It can't fit the tiny keyhole. You need to SCALE first to shrink it, THEN rotate."; break;
        case 8: anti="You tried TRANSLATION instead of PROJECTION. The car moves under the lasers but stays 3D — the lasers still hit it! Only projection flattens the car to a line, letting it slide through."; break;
        case 9: anti="You tried just one big TRANSLATION. The car slides to the vault but stays upright and full-sized — it doesn't fit through the narrow passages! Each transform in the chain serves a different purpose."; break;
    }
    my=TxtBox(mx,my,w-40,anti,15,C_TEXT,55);
    my+=16;
    my=TxtBox(mx,my,w-40,"Key insight: Every transform has a specific geometric job. Picking the wrong tool produces the wrong geometry, even if the math 'works'.",14,C_GOLD,55);

    if(Btn(x+w/2-80,y+h-50,160,36,"Got it!",false)) g_showAnti=false;
}

// ============================================================================
// REAL-WORLD CARD
// ============================================================================
void DrawRealWorldCard(){
    int w=560,h=300,x=g_sw/2-w/2,y=g_sh/2-h/2;
    DrawRectangle(0,0,g_sw,g_sh,{0,0,0,160});
    DrawRectangle(x,y,w,h,{25,40,60,255});
    DrawRectangleLines(x,y,w,h,C_TEAL);
    int mx=x+20,my=y+20;
    char buf[128]; sprintf(buf,"Level %d Complete!",g_lvl+1);
    DrawText(buf,mx,my,24,C_OK); my+=36;
    sprintf(buf,"Where this shows up in the real world:");
    my=TxtBox(mx,my,w-40,buf,16,C_HL,55);
    my=TxtBox(mx,my,w-40,RealWorld(g_lvl),16,C_TEAL,55);
    my+=20;
    const char* ext="This same math powers: GPS navigation, Photoshop, game engines, MRI scanners, machine learning, and every frame your GPU renders.";
    my=TxtBox(mx,my,w-40,ext,14,C_TEXT,55);
    if(Btn(x+w/2-80,y+h-55,160,36,"Continue",false,C_BTNO)){
        if(g_lvl+1<MAX_LVL) StartLvl(g_lvl+1);
        else g_app=AM_MENU;
    }
}

// ============================================================================
// COMPOSITION VISUALIZER
// ============================================================================
void DrawComposeVis(){
    int w=700,h=520,x=g_sw/2-w/2,y=g_sh/2-h/2;
    DrawRectangle(0,0,g_sw,g_sh,{0,0,0,180});
    DrawRectangle(x,y,w,h,C_PANEL);
    DrawRectangleLines(x,y,w,h,C_HL);
    int mx=x+20,my=y+20;
    DrawText("Composition Visualizer",mx,my,26,C_HL); my+=36;
    DrawText("Watch how transforms combine step-by-step:",mx,my,16,C_TEXT); my+=24;

    const char* stepName[4]={"Step 1: Original","Step 2: After Rotation","Step 3: After Scale","Step 4: After Translation"};
    Mat3 steps[4]={Mat3::Identity(),Mat3::Rotate(30),Mat3::Scale(1.5f,1)*Mat3::Rotate(30),Mat3::Translate(2,1)*Mat3::Scale(1.5f,1)*Mat3::Rotate(30)};

    // Mini grid for current step
    int miniGX=x+350, miniGY=y+h/2, miniSc=40;
    auto miniTS=[&](float gx,float gy,const Mat3& mat)->Vec2{
        Vec2 v=mat.TransformPoint(gx,gy);
        return Vec2(miniGX+v.x*miniSc,miniGY-v.y*miniSc);
    };
    // Draw mini grid
    for(int i=-4;i<=4;++i){
        Vec2 a=miniTS(i,-4,steps[g_compStep]),b=miniTS(i,4,steps[g_compStep]);
        DrawLine((int)a.x,(int)a.y,(int)b.x,(int)b.y,(i==0)?C_AXES:C_GRID);
        a=miniTS(-4,i,steps[g_compStep]); b=miniTS(4,i,steps[g_compStep]);
        DrawLine((int)a.x,(int)a.y,(int)b.x,(int)b.y,(i==0)?C_AXES:C_GRID);
    }
    // Mini shape
    for(int i=0;i<SC;++i){
        Vec2 a=miniTS(SP[i*2][0],SP[i*2][1],steps[g_compStep]);
        Vec2 b=miniTS(SP[i*2+1][0],SP[i*2+1][1],steps[g_compStep]);
        DrawLineEx({a.x,a.y},{b.x,b.y},2,C_SHAPE);
    }

    my=TxtBox(mx,my,300,stepName[g_compStep],18,C_GOLD,40);
    my+=10;
    char buf[256];
    sprintf(buf,"Current matrix: [[%.2f, %.2f, %.2f], [%.2f, %.2f, %.2f]]",
        steps[g_compStep].m[0][0],steps[g_compStep].m[0][1],steps[g_compStep].m[0][2],
        steps[g_compStep].m[1][0],steps[g_compStep].m[1][1],steps[g_compStep].m[1][2]);
    my=TxtBox(mx,my,300,buf,14,C_TEXT,35);
    my+=10;
    my=TxtBox(mx,my,300,"Each step multiplies a new transform onto the LEFT of the current matrix. The result is a SINGLE matrix that does everything at once!",14,C_OK,35);

    if(Btn(x+30,y+h-60,140,36,"< Prev",false)&&g_compStep>0)g_compStep--;
    if(Btn(x+w-170,y+h-60,140,36,"Next >",false)&&g_compStep<3)g_compStep++;
    if(Btn(x+w/2-70,y+h-60,140,36,"Close",false))g_showComposeVis=false;
}

// ============================================================================
// LESSON DRAWING HELPERS
// ============================================================================
void LDrawVec(Vec2 from,Vec2 to,Color c,const char* label,float thick=3){
    Vec2 sf=TS(from.x,from.y,Mat3::Identity()),st=TS(to.x,to.y,Mat3::Identity());
    DrawArrow(sf,st,c,thick);
    if(label)DrawText(label,(int)st.x+6,(int)st.y-6,16,c);
}
void LDrawPt(Vec2 p,Color c,const char* label){
    Vec2 s=TS(p.x,p.y,Mat3::Identity());
    DrawCircle((int)s.x,(int)s.y,4,c);
    if(label)DrawText(label,(int)s.x+8,(int)s.y-8,14,c);
}
void LDrawLine(Vec2 a,Vec2 b,Color c,float th=2){
    Vec2 sa=TS(a.x,a.y,Mat3::Identity()),sb=TS(b.x,b.y,Mat3::Identity());
    DrawLineEx({sa.x,sa.y},{sb.x,sb.y},th,c);
}
void LDrawDash(Vec2 a,Vec2 b,Color c,float seg=8,float th=1.5f){
    Vec2 sa=TS(a.x,a.y,Mat3::Identity()),sb=TS(b.x,b.y,Mat3::Identity());
    float dx=sb.x-sa.x,dy=sb.y-sa.y,len=sqrtf(dx*dx+dy*dy);
    if(len<0.1f)return; dx/=len; dy/=len;
    float pos=0;
    while(pos<len){float s1=pos,s2=fminf(pos+seg,len);
        DrawLineEx({sa.x+s1*dx,sa.y+s1*dy},{sa.x+s2*dx,sa.y+s2*dy},th,c);
        pos+=seg*2;
    }
}

// ============================================================================
// LESSON 1: DETERMINANT
// ============================================================================
void LessonDet(){
    Mat3 m=g_lmat;
    float a=m.m[0][0],b=m.m[0][1],c=m.m[1][0],d=m.m[1][1];
    float det=a*d-b*c;
    Vec2 col1(a,c),col2(b,d),o(0,0);
    LDrawVec(o,col1,C_I,"col1",3);
    LDrawVec(o,col2,C_J,"col2",3);
    LDrawVec(col1,col1+col2,C_TEAL,"",2);
    LDrawVec(col2,col1+col2,C_TEAL,"",2);
    LDrawPt(o,C_AXES,"origin");
    LDrawPt(col1+col2,C_TEAL,"col1+col2");
    // Shade parallelogram
    Vec2 so=TS(0,0,Mat3::Identity()),s1=TS(a,c,Mat3::Identity()),
         s2=TS(b,d,Mat3::Identity()),s12=TS(a+b,c+d,Mat3::Identity());
    DrawTriangle({so.x,so.y},{s1.x,s1.y},{s12.x,s12.y},{255,230,80,50});
    DrawTriangle({so.x,so.y},{s12.x,s12.y},{s2.x,s2.y},{255,230,80,50});
    char buf[128];
    sprintf(buf,"det = %.2f * %.2f - %.2f * %.2f = %.3f",a,d,b,c,det);
    DrawText(buf,20,80,18,C_HL);
    DrawText("The determinant is the SIGNED AREA of the parallelogram",20,105,16,C_TEXT);
    DrawText("formed by the column vectors.",20,123,16,C_TEXT);
}

// ============================================================================
// LESSON 2: DOT PRODUCT
// ============================================================================
void LessonDot(){
    Vec2 a=g_va,b=g_vb;
    float dot=Dot(a,b),la=Length(a),lb=Length(b);
    float cosTheta=(la*lb>0.001f)?dot/(la*lb):0;
    float theta=acosf(fmaxf(-1,fminf(1,cosTheta)))*180/3.14159265f;
    LDrawVec(Vec2(0,0),a,C_I,"a",3.5f);
    LDrawVec(Vec2(0,0),b,C_J,"b",3.5f);
    Vec2 proj=Project(b,a);
    LDrawDash(b,proj,C_PNK);
    LDrawVec(Vec2(0,0),proj,C_PURP,"proj_a(b)",2.5f);
    if(Length(b-proj)>0.1f){
        Vec2 perp=b-proj;
        Vec2 sp=TS(proj.x,proj.y,Mat3::Identity());
        Vec2 sn=Normalize(perp),st=Normalize(a);
        float sz=10;
        DrawLineEx({sp.x+sz*st.x,sp.y-sz*st.y},{sp.x+sz*st.x+sz*sn.x,sp.y-sz*st.y-sz*sn.y},1.5f,C_AXES);
        DrawLineEx({sp.x+sz*st.x+sz*sn.x,sp.y-sz*st.y-sz*sn.y},{sp.x+sz*sn.x,sp.y-sz*sn.y},1.5f,C_AXES);
    }
    char buf[256];
    sprintf(buf,"a . b = %.2f * %.2f + %.2f * %.2f = %.3f",a.x,b.x,a.y,b.y,dot);
    DrawText(buf,20,80,18,C_HL);
    sprintf(buf,"|a|=%.2f  |b|=%.2f  angle=%.1f deg  cos=%.3f",la,lb,theta,cosTheta);
    DrawText(buf,20,105,16,C_TEXT);
    DrawText("Dot product measures ALIGNMENT. >0=same way, <0=opposite, =0=perpendicular.",20,125,15,C_TEXT);
}

// ============================================================================
// LESSON 3: PROJECTION
// ============================================================================
void LessonProj(){
    Vec2 v=g_va,u=g_vb;
    Vec2 proj=Project(v,u),perp=v-proj;
    Vec2 un=Normalize(u);
    LDrawLine(un*(-10),un*10,C_GRID,2);
    LDrawVec(Vec2(0,0),u,C_J,"u",3);
    LDrawVec(Vec2(0,0),v,C_I,"v",3);
    LDrawVec(Vec2(0,0),proj,C_PURP,"proj_u(v)",3);
    LDrawDash(v,proj,C_PNK);
    if(Length(perp)>0.1f)LDrawVec(proj,v,C_ORG,"perp",2);
    Vec2 sp=TS(proj.x,proj.y,Mat3::Identity());
    float sz=10;
    DrawLineEx({sp.x+sz*un.x,sp.y-sz*un.y},{sp.x+sz*un.x+sz*perp.x/Length(perp),sp.y-sz*un.y-sz*perp.y/Length(perp)},1.5f,C_AXES);
    DrawLineEx({sp.x+sz*un.x+sz*perp.x/Length(perp),sp.y-sz*un.y-sz*perp.y/Length(perp)},{sp.x+sz*perp.x/Length(perp),sp.y-sz*perp.y/Length(perp)},1.5f,C_AXES);
    float vu=Dot(v,u),uu=LengthSq(u);
    char buf[256];
    sprintf(buf,"proj = (v.u / |u|^2) * u = (%.3f / %.3f) * u",vu,uu);
    DrawText(buf,20,80,17,C_HL);
    sprintf(buf,"proj = (%.3f, %.3f)    perp = (%.3f, %.3f)",proj.x,proj.y,perp.x,perp.y);
    DrawText(buf,20,105,16,C_TEXT);
    DrawText("v = proj + perp  (orthogonal decomposition)",20,125,15,C_TEXT);
}

// ============================================================================
// LESSON 4: INVERSE MATRIX
// ============================================================================
void LessonInv(){
    Mat3 m=g_lmat;
    Mat3 inv=Inverse2x2(m);
    float det=m.Determinant2x2();
    DrawGrid(m); DrawBasis(m);
    if(g_lshowInv){DrawGrid(inv); DrawBasis(inv);}
    float a=m.m[0][0],b=m.m[0][1],c=m.m[1][0],d=m.m[1][1];
    if(fabsf(det)<0.001f){
        DrawText("Matrix is SINGULAR (det=0). No inverse exists!",20,80,18,C_WARN);
        DrawText("The transformation collapses space. Information is lost forever.",20,105,16,C_TEXT);
    }else{
        char buf[256];
        sprintf(buf,"det = %.3f    1/det = %.3f",det,1/det);
        DrawText(buf,20,80,17,C_HL);
        sprintf(buf,"A^-1 = (1/%.3f) * [[%.2f, %.2f], [%.2f, %.2f]]",det,d,-b,-c,a);
        DrawText(buf,20,105,16,C_TEXT);
        sprintf(buf,"A * A^-1 = [[%.2f, %.2f], [%.2f, %.2f]]",
            a*inv.m[0][0]+b*inv.m[1][0],a*inv.m[0][1]+b*inv.m[1][1],
            c*inv.m[0][0]+d*inv.m[1][0],c*inv.m[0][1]+d*inv.m[1][1]);
        DrawText(buf,20,125,16,C_OK);
        DrawText("The inverse UNDOES the original transform!",20,147,15,C_TEXT);
    }
    DrawText("Press SPACE to toggle inverse grid overlay",20,170,14,C_TEXT);
}

// ============================================================================
// LESSON 5: EIGENVECTORS
// ============================================================================
void LessonEigen(){
    Mat3 m=g_lmat;
    float l1,l2;
    bool hasReal=Eigenvalues2x2(m,l1,l2);
    DrawGrid(m); DrawBasis(m);
    if(hasReal){
        Vec2 ev1=Eigenvector2x2(m,l1),ev2=Eigenvector2x2(m,l2);
        if(g_lshowEigVec[0]){
            LDrawLine(ev1*(-20),ev1*20,C_PURP,3);
            Vec2 tev1=m.TransformVector(ev1.x,ev1.y);
            LDrawVec(Vec2(0,0),ev1*3,C_PURP,"v1",3);
            LDrawVec(Vec2(0,0),tev1*3,C_PNK,"Av1",3);
        }
        if(g_lshowEigVec[1]&&fabsf(l1-l2)>0.01f){
            LDrawLine(ev2*(-20),ev2*20,C_TEAL,3);
            Vec2 tev2=m.TransformVector(ev2.x,ev2.y);
            LDrawVec(Vec2(0,0),ev2*3,C_TEAL,"v2",3);
            LDrawVec(Vec2(0,0),tev2*3,C_ORG,"Av2",3);
        }
        char buf[256];
        sprintf(buf,"Eigenvalues: l1 = %.3f, l2 = %.3f",l1,l2);
        DrawText(buf,20,80,18,C_HL);
        DrawText("Eigenvectors are directions that ONLY SCALE (no rotation)!",20,105,16,C_TEXT);
        sprintf(buf,"Characteristic: l^2 - %.2f*l + %.2f = 0",m.m[0][0]+m.m[1][1],m.Determinant2x2());
        DrawText(buf,20,125,15,C_TEXT);
    }else{
        DrawText("Complex eigenvalues! No real eigenvectors.",20,80,18,C_WARN);
        DrawText("This happens for rotations (no direction stays fixed).",20,105,16,C_TEXT);
    }
    DrawText("Press 1/2 to toggle eigenvectors",20,170,14,C_TEXT);
}

// ============================================================================
// LESSON 6: CRAMER'S RULE
// ============================================================================
void LessonCramer(){
    float t=g_lp;
    Vec2 rhs=g_va*(1+t)+g_vb*(1-t*0.5f);
    Mat3 A; A.m[0][0]=g_va.x;A.m[1][0]=g_va.y;A.m[0][1]=g_vb.x;A.m[1][1]=g_vb.y;
    float D=A.Determinant2x2();
    Mat3 Dx=A; Dx.m[0][0]=rhs.x; Dx.m[1][0]=rhs.y;
    Mat3 Dy=A; Dy.m[0][1]=rhs.x; Dy.m[1][1]=rhs.y;
    float dX=Dx.Determinant2x2(),dY=Dy.Determinant2x2();
    Vec2 sol=(fabsf(D)>0.001f)?Vec2(dX/D,dY/D):Vec2(0,0);
    LDrawVec(Vec2(0,0),g_va,C_I,"col1",3);
    LDrawVec(Vec2(0,0),g_vb,C_J,"col2",3);
    LDrawVec(Vec2(0,0),rhs,C_ORG,"rhs",3);
    LDrawPt(sol,C_OK,"solution");
    Vec2 so=TS(0,0,Mat3::Identity()),s1=TS(g_va.x,g_va.y,Mat3::Identity()),
         s2=TS(g_vb.x,g_vb.y,Mat3::Identity()),sr=TS(rhs.x,rhs.y,Mat3::Identity()),
         ss=TS(sol.x,sol.y,Mat3::Identity());
    DrawTriangle({so.x,so.y},{s1.x,s1.y},{sr.x,sr.y},{255,100,100,40});
    DrawTriangle({so.x,so.y},{s2.x,s2.y},{sr.x,sr.y},{100,255,100,40});
    char buf[256];
    sprintf(buf,"D=%.3f  Dx=%.3f  Dy=%.3f  =>  x=%.3f  y=%.3f",D,dX,dY,sol.x,sol.y);
    DrawText(buf,20,80,17,C_HL);
    DrawText("Cramer's Rule: Replace a column with RHS, compute det, divide by D.",20,105,15,C_TEXT);
}

// ============================================================================
// LESSON 7: COLUMN & NULL SPACE
// ============================================================================
void LessonSpaces(){
    Mat3 m=g_lmat;
    Vec2 c1=m.TransformVector(1,0),c2=m.TransformVector(0,1);
    float det=m.Determinant2x2();
    LDrawVec(Vec2(0,0),c1,C_I,"col1",3.5f);
    LDrawVec(Vec2(0,0),c2,C_J,"col2",3.5f);
    if(fabsf(det)>0.01f){
        Vec2 o=TS(0,0,Mat3::Identity()),a=TS(c1.x*8,c1.y*8,Mat3::Identity()),
             b=TS(c2.x*8,c2.y*8,Mat3::Identity()),ab=TS(c1.x*8+c2.x*8,c1.y*8+c2.y*8,Mat3::Identity());
        DrawTriangle({o.x,o.y},{a.x,a.y},{ab.x,ab.y},{100,200,255,30});
        DrawTriangle({o.x,o.y},{ab.x,ab.y},{b.x,b.y},{100,200,255,30});
        DrawText("Column Space: ALL of R^2 (full plane)",20,80,18,C_HL);
    }else{
        Vec2 dir=(Length(c1)>0.01f)?c1:c2;
        if(Length(dir)>0.01f)LDrawLine(dir*(-20),dir*20,{255,200,100,255},4);
        DrawText("Column Space: just a LINE (rank 1)",20,80,18,C_WARN);
    }
    if(fabsf(det)<0.01f){
        Vec2 ns;
        if(fabsf(c1.x)>0.001f||fabsf(c1.y)>0.001f)ns=Vec2(-c1.y,c1.x);
        else ns=Vec2(-c2.y,c2.x);
        ns=Normalize(ns);
        LDrawLine(ns*(-20),ns*20,{255,80,80,255},4);
        DrawText("Null Space: vectors squashed to zero",20,105,16,C_WARN);
    }else{
        DrawText("Null Space: {0} only (trivial)",20,105,16,C_OK);
    }
    DrawText("Column Space = span of columns = all possible outputs",20,130,15,C_TEXT);
    DrawText("Null Space = all inputs that map to zero",20,148,15,C_TEXT);
}

// ============================================================================
// LESSON 8: BASIS TRANSFORMATION
// ============================================================================
void LessonBasis(){
    Vec2 e1(1,0),e2(0,1);
    Mat3 m=g_lmat;
    Vec2 b1=m.TransformVector(1,0),b2=m.TransformVector(0,1);
    LDrawVec(Vec2(0,0),e1,{C_I.r,C_I.g,C_I.b,80},"e1",2);
    LDrawVec(Vec2(0,0),e2,{C_J.r,C_J.g,C_J.b,80},"e2",2);
    LDrawVec(Vec2(0,0),b1,C_I,"b1",3.5f);
    LDrawVec(Vec2(0,0),b2,C_J,"b2",3.5f);
    Vec2 p(2,1.5f);
    LDrawPt(p,C_ORG,"P");
    float det=m.Determinant2x2();
    Vec2 pNew(0,0);
    if(fabsf(det)>0.001f){Mat3 inv=Inverse2x2(m);pNew=inv.TransformVector(p.x,p.y);}
    char buf[256];
    sprintf(buf,"Standard: P = (%.2f, %.2f)     New basis: P = %.2f*b1 + %.2f*b2",p.x,p.y,pNew.x,pNew.y);
    DrawText(buf,20,80,17,C_HL);
    DrawText("Same point, different numbers! The basis vectors changed.",20,105,16,C_TEXT);
}

// ============================================================================
// LESSON DISPATCHER
// ============================================================================
void DrawLesson(){
    switch(g_lesson){
        case LT_DET:LessonDet();break;
        case LT_DOT:LessonDot();break;
        case LT_PROJ:LessonProj();break;
        case LT_INV:LessonInv();break;
        case LT_EIGEN:LessonEigen();break;
        case LT_CRAMER:LessonCramer();break;
        case LT_SPACES:LessonSpaces();break;
        case LT_BASIS:LessonBasis();break;
        default:break;
    }
}

void DrawLessonPanel(){
    int px=g_sw-PW;
    DrawRectangle(px,0,PW,g_sh,C_PANEL);
    DrawLine(px,0,px,g_sh,{50,50,60,255});
    int mx=px+14,my=14;
    DrawText("Interactive Lessons",mx,my,20,C_HL); my+=28;
    my=TxtBox(mx,my,PW-28,"Learn linear algebra concepts step-by-step with visual proofs.",14,C_TEXT,44);
    my+=10;

    int bw=PW-28,bh=24;
    for(int i=1;i<LT_COUNT;++i){
        if(Btn(mx,my,bw,bh,LTN[i],g_lesson==(LT)i)){
            g_lesson=(LT)i;
            g_lmat=Mat3::Identity(); g_va=Vec2(3,1); g_vb=Vec2(1,2);
            g_lp=0; g_lshowInv=false; g_lshowEigVec[0]=g_lshowEigVec[1]=true;
        }
        my+=bh+3;
    }
    my+=8;

    int maxTextY=g_sh-55;
    auto addText=[&](const char* t,int fs,Color c,int mc)->void{if(my>=maxTextY)return;my=TxtBox(mx,my,PW-28,t,fs,c,mc);};

    if(g_lesson==LT_DET){addText("--- Determinant ---",16,C_HL,44);addText("det = a*d - b*c. Measures area scaling and orientation.",13,C_TEXT,48);addText("Wheel: change matrix",13,{150,200,255,255},48);}
    else if(g_lesson==LT_DOT){addText("--- Dot Product ---",16,C_HL,44);addText("a.b = |a||b|cos(theta). Measures alignment.",13,C_TEXT,48);addText("Wheel: rotate b. Shift+Wheel: scale.",13,{150,200,255,255},48);}
    else if(g_lesson==LT_PROJ){addText("--- Projection ---",16,C_HL,44);addText("proj_u(v) = (v.u/|u|^2)*u. Shadow of v on u.",13,C_TEXT,48);addText("Wheel: rotate v. Shift+Wheel: rotate u.",13,{150,200,255,255},48);}
    else if(g_lesson==LT_INV){addText("--- Inverse Matrix ---",16,C_HL,44);addText("A^-1 undoes A. Exists only when det != 0.",13,C_TEXT,48);addText("Wheel: change matrix. SPACE: toggle inverse.",13,{150,200,255,255},48);}
    else if(g_lesson==LT_EIGEN){addText("--- Eigenvectors ---",16,C_HL,44);addText("A*v = lambda*v. Directions that only stretch.",13,C_TEXT,48);addText("Wheel: change matrix. 1/2: toggle eigenvectors.",13,{150,200,255,255},48);}
    else if(g_lesson==LT_CRAMER){addText("--- Cramer's Rule ---",16,C_HL,44);addText("Solve Ax=b with determinants.",13,C_TEXT,48);addText("Wheel: move RHS vector.",13,{150,200,255,255},48);}
    else if(g_lesson==LT_SPACES){addText("--- Column & Null Space ---",16,C_HL,44);addText("Column space = outputs. Null space = inputs -> 0.",13,C_TEXT,48);addText("Wheel: change matrix columns.",13,{150,200,255,255},48);}
    else if(g_lesson==LT_BASIS){addText("--- Basis Transformation ---",16,C_HL,44);addText("Same point, different coordinates.",13,C_TEXT,48);addText("Wheel: rotate new basis.",13,{150,200,255,255},48);}

    int by=g_sh-40;
    DrawRectangle(mx-4,by-4,bw+8,34,{40,40,55,255});
    Btn(mx,by,bw,28,"Back to Menu",false);
    if(GetMousePosition().x>=mx&&GetMousePosition().x<=mx+bw&&
        GetMousePosition().y>=by&&GetMousePosition().y<=by+28&&
        IsMouseButtonPressed(MOUSE_LEFT_BUTTON)){g_app=AM_MENU;g_lesson=LT_NONE;}
}

void UpdateLesson(){
    float w=GetMouseWheelMove();
    bool sh=IsKeyDown(KEY_LEFT_SHIFT)||IsKeyDown(KEY_RIGHT_SHIFT);
    if(g_lesson==LT_DET){if(w!=0){g_lp+=w*0.05f;g_lmat=Mat3::Rotate(g_lp*180)*Mat3::Scale(1+g_lp*0.5f,1-g_lp*0.3f);}}
    else if(g_lesson==LT_DOT){if(w!=0){if(sh){float s=1+w*0.1f;g_vb=g_vb*s;}else{float a=w*5;float cs=cosf(a*3.14159f/180),sn=sinf(a*3.14159f/180);float nx=g_vb.x*cs-g_vb.y*sn,ny=g_vb.x*sn+g_vb.y*cs;g_vb=Vec2(nx,ny);}}}
    else if(g_lesson==LT_PROJ){if(w!=0){if(sh){float a=w*5;float cs=cosf(a*3.14159f/180),sn=sinf(a*3.14159f/180);float nx=g_vb.x*cs-g_vb.y*sn,ny=g_vb.x*sn+g_vb.y*cs;g_vb=Vec2(nx,ny);}else{float a=w*5;float cs=cosf(a*3.14159f/180),sn=sinf(a*3.14159f/180);float nx=g_va.x*cs-g_va.y*sn,ny=g_va.x*sn+g_va.y*cs;g_va=Vec2(nx,ny);}}}
    else if(g_lesson==LT_INV){if(w!=0)g_lmat=Mat3::Rotate(g_lp*180)*Mat3::ShearX(g_lp);if(IsKeyPressed(KEY_SPACE))g_lshowInv=!g_lshowInv;}
    else if(g_lesson==LT_EIGEN){if(w!=0){g_lp+=w*0.05f;g_lmat=Mat3::Rotate(g_lp*90)*Mat3::Scale(1.2f,0.8f);}if(IsKeyPressed(KEY_ONE))g_lshowEigVec[0]=!g_lshowEigVec[0];if(IsKeyPressed(KEY_TWO))g_lshowEigVec[1]=!g_lshowEigVec[1];}
    else if(g_lesson==LT_CRAMER){if(w!=0)g_lp+=w*0.05f;}
    else if(g_lesson==LT_SPACES){if(w!=0){g_lp+=w*0.05f;g_lmat=Mat3::Scale(1+g_lp,1)*Mat3::ShearX(g_lp*2);}}
    else if(g_lesson==LT_BASIS){if(w!=0){g_lp+=w*0.05f;g_lmat=Mat3::Rotate(g_lp*180);}}
}

// ============================================================================
// COORDINATE RACE MINI-GAME
// ============================================================================
void DrawRace(){
    DrawRectangle(0,0,g_sw-PW,g_sh,C_BG);
    DrawGrid(Mat3::Identity());

    Mat3 m=g_lmat;
    Vec2 p=g_racePt;
    Vec2 direct=m.TransformPoint(p.x,p.y);
    Vec2 i=m.TransformVector(1,0),j=m.TransformVector(0,1);
    Vec2 manual=i*p.x+j*p.y;
    if(m.m[0][2]!=0||m.m[1][2]!=0)manual=manual+Vec2(m.m[0][2],m.m[1][2]);

    // Draw point and paths
    LDrawPt(p,C_ORG,"P");
    LDrawPt(direct,C_I,"A*P (direct)");
    LDrawPt(manual,C_J,"x*i + y*j (manual)");
    LDrawDash(p,direct,C_I);
    LDrawDash(p,manual,C_J);

    // Animate race
    if(g_raceRunning){
        g_raceT+=GetFrameTime()*2;
        if(g_raceT>1)g_raceT=1;
    }
    Vec2 racePos=Vec2(p.x+(direct.x-p.x)*g_raceT,p.y+(direct.y-p.y)*g_raceT);
    LDrawPt(racePos,C_GOLD,"");

    char buf[256];
    sprintf(buf,"Coordinate Race: Both paths arrive at (%.2f, %.2f)!",direct.x,direct.y);
    DrawText(buf,20,80,18,C_HL);
    DrawText("The matrix multiplication and the basis-vector recipe are THE SAME operation.",20,105,16,C_TEXT);
    DrawText("P = x*i + y*j  ->  A*P = x*(new i) + y*(new j)",20,125,16,C_GOLD);

    int px=g_sw-PW;
    DrawRectangle(px,0,PW,g_sh,C_PANEL);
    DrawLine(px,0,px,g_sh,{50,50,60,255});
    int mx=px+14,my=14;
    DrawText("Coordinate Race",mx,my,22,C_HL); my+=32;
    my=TxtBox(mx,my,PW-28,"See that matrix multiplication and the basis-vector recipe produce the exact same result!",14,C_TEXT,44);
    my+=16;
    if(Btn(mx,my,PW-28,28,g_raceRunning?"Reset Race":"Start Race",false)){
        g_raceRunning=!g_raceRunning; if(!g_raceRunning)g_raceT=0;
    }
    my+=36;
    DrawText("Matrix:",mx,my,16,C_HL); my+=20;
    sprintf(buf,"[[%.2f, %.2f], [%.2f, %.2f]]",m.m[0][0],m.m[0][1],m.m[1][0],m.m[1][1]);
    my=TxtBox(mx,my,PW-28,buf,14,C_TEXT,44);
    my+=10;
    DrawText("Controls:",mx,my,16,C_HL); my+=20;
    my=TxtBox(mx,my,PW-28,"Wheel: rotate matrix. Shift+Wheel: scale.",14,C_TEXT,44);
    my=g_sh-40;
    DrawRectangle(mx-4,my-4,PW-20,34,{40,40,55,255});
    Btn(mx,my,PW-28,28,"Back to Menu",false);
    if(GetMousePosition().x>=mx&&GetMousePosition().x<=mx+PW-28&&
        GetMousePosition().y>=my&&GetMousePosition().y<=my+28&&
        IsMouseButtonPressed(MOUSE_LEFT_BUTTON))g_app=AM_MENU;
}

void UpdateRace(){
    float w=GetMouseWheelMove();
    bool sh=IsKeyDown(KEY_LEFT_SHIFT)||IsKeyDown(KEY_RIGHT_SHIFT);
    if(w!=0){
        if(sh){float s=1+w*0.1f; g_lmat.m[0][0]*=s; g_lmat.m[1][1]*=s;}
        else{float a=w*5; float cs=cosf(a*3.14159f/180),sn=sinf(a*3.14159f/180);
            Mat3 rot; rot.m[0][0]=cs; rot.m[0][1]=-sn; rot.m[1][0]=sn; rot.m[1][1]=cs;
            g_lmat=rot*g_lmat;
        }
        g_raceT=0; g_raceRunning=false;
    }
}

// ============================================================================
// MISCONCEPTION QUIZ
// ============================================================================
void DrawQuiz(){
    ClearBackground(C_BG);
    int cx=g_sw/2;
    DrawText("Misconception Check",cx-MeasureText("Misconception Check",36)/2,60,36,C_HL);

    QuizQ& q=g_quiz[g_qidx];
    int bx=cx-250, by=160, bw=500, bh=40;

    char buf[64];
    sprintf(buf,"Question %d of %d",g_qidx+1,MAX_QUIZ);
    DrawText(buf,cx-MeasureText(buf,20)/2,120,20,C_TEXT);

    by=TxtBox(bx,by,bw,q.q,18,C_TEXT,50);
    by+=40;

    if(!g_qanswered){
        if(Btn(bx,by,bw,bh,"True",false)){
            g_qanswered=true; g_qlastCorrect=(q.ans==true);
            if(g_qlastCorrect)g_qcorrect++;
        }
        by+=bh+12;
        if(Btn(bx,by,bw,bh,"False",false)){
            g_qanswered=true; g_qlastCorrect=(q.ans==false);
            if(g_qlastCorrect)g_qcorrect++;
        }
    }else{
        DrawText(g_qlastCorrect?"CORRECT!":"INCORRECT",cx-80,by,24,g_qlastCorrect?C_OK:C_WARN);
        by+=36;
        by=TxtBox(bx,by,bw,q.explain,16,g_qlastCorrect?C_OK:C_WARN,50);
        by+=30;
        if(g_qidx+1<MAX_QUIZ){
            if(Btn(bx,by,bw,bh,"Next Question",false,C_BTNO)){g_qidx++;g_qanswered=false;}
        }else{
            char res[128];
            sprintf(res,"Quiz Complete! Score: %d/%d",g_qcorrect,MAX_QUIZ);
            DrawText(res,cx-MeasureText(res,24)/2,by,24,C_HL);
            by+=40;
            if(Btn(bx,by,bw,bh,"Back to Menu",false)){g_app=AM_MENU;g_qidx=0;g_qcorrect=0;g_qanswered=false;}
        }
    }
}

// ============================================================================
// SCREENS
// ============================================================================
void DrawMenu(){
    ClearBackground(C_BG);
    int cx=g_sw/2;
    DrawText("LINEAR ALGEBRA HEIST",cx-MeasureText("LINEAR ALGEBRA HEIST",44)/2,80,44,C_HL);
    DrawText("Every linear transformation in 2D is completely described by where two arrows land.",cx-MeasureText("Every linear transformation in 2D is completely described by where two arrows land.",18)/2,140,18,C_TEXT);
    DrawText("This game lets you feel that fact.",cx-MeasureText("This game lets you feel that fact.",18)/2,165,18,C_TEXT);

    int bw=460, bh=52, bx=cx-bw/2, by=230;
    if(Btn(bx,by,bw,bh,"Play Puzzle Mode (10 Heist Levels)",false)){g_app=AM_PUZZLE;StartLvl(0);}
    by+=bh+12;
    if(Btn(bx,by,bw,bh,"Free Play Mode (Explore Transforms)",false)){g_app=AM_FREE;ResetLvl();}
    by+=bh+12;
    if(Btn(bx,by,bw,bh,"Interactive Lessons (8 Topics)",false)){g_app=AM_LESSON;g_lesson=LT_DET;}
    by+=bh+12;
    if(Btn(bx,by,bw,bh,"Coordinate Race Mini-Game",false)){g_app=AM_RACE;g_lmat=Mat3::Identity();g_raceT=0;g_raceRunning=false;}
    by+=bh+12;
    if(Btn(bx,by,bw,bh,"Misconception Quiz (8 Questions)",false)){g_app=AM_QUIZ;g_qidx=0;g_qcorrect=0;g_qanswered=false;}
    by+=bh+24;

    DrawText("Lessons cover:",cx-180,by,18,C_HL);
    by+=26;
    const char* topics="Determinant  |  Dot Product  |  Projection  |  Inverse Matrices\nEigenvectors  |  Cramer's Rule  |  Column/Null Space  |  Basis Change";
    TxtBox(cx-200,by,400,topics,15,C_TEXT,50);
    by+=70;
    DrawText("Controls: Click to select  |  F11 toggles fullscreen  |  ESC quits",cx-260,g_sh-50,17,{150,150,170,255});
}

void DrawPuzzleUI(){
    const Puzzle& p=g_lvls[g_lvl];
    int mx=g_sw-PW+14;
    DrawRectangle(g_sw-PW,0,PW,90,C_PANEL);
    DrawText(p.title,mx,12,18,C_HL);
    TxtBox(mx,34,PW-28,p.story,14,C_TEXT,48);

    int btnCount=g_won?5:4;
    int totalBtnH=btnCount*(26+4)+4;
    int by=g_sh-totalBtnH;
    if(by<g_sh-160)by=g_sh-160;
    int bx=mx;

    int my=by-150;
    if(my<520)my=520;
    DrawText("--- Objective ---",mx,my,17,C_WARN);
    my=TxtBox(mx,my+18,PW-28,p.obj,15,{255,220,150,255},46);
    my+=10;
    if(g_hint){
        DrawText("--- Hint ---",mx,my,16,C_HL);
        my=TxtBox(mx,my+16,PW-28,p.hint,14,{180,220,255,255},48);
        my+=8;
    }
    if(!g_won){
        float err=GetErr(g_cur,p.target);
        DrawText("--- Match Accuracy ---",mx,my,16,C_HL); my+=20;
        char b[64]; sprintf(b,"Error: %.3f (need < %.2f)",err,p.tol);
        DrawText(b,mx,my,14,(err<p.tol*2)?C_OK:C_I); my+=18;
        float r=1-fminf(err/(p.tol*3),1);
        DrawRectangle(mx,my,200,10,{60,60,70,255});
        DrawRectangle(mx,my,(int)(200*r),10,(r>0.7f)?C_OK:C_WARN);
        my+=20;
    }

    if(!g_won){
        if(Btn(bx,by,PW-28,26,"Check Solution",false,C_BTNO)){
            if(CheckWin(g_cur,p.target,p.tol)){g_won=true;g_wt=0;}
        }
        by+=30;
        if(Btn(bx,by,PW-28,26,g_hint?"Hide Hint":"Show Hint",false))g_hint=!g_hint;
        by+=30;
    }else{
        DrawText("SOLVED!",bx+20,by,24,C_OK); by+=28;
        if(Btn(bx,by,PW-28,26,"Next Level",false,C_BTNO)){
            if(g_lvl+1<MAX_LVL)StartLvl(g_lvl+1);else g_app=AM_MENU;
        }
        by+=30;
        if(Btn(bx,by,PW-28,26,"Replay Level",false)){ResetLvl();g_tm=g_lvls[g_lvl].allow[0];}
        by+=30;
    }
    if(Btn(bx,by,PW-28,26,"Back to Menu",false))g_app=AM_MENU;
    by+=30;
    if(Btn(bx,by,PW/2-4,26,"Reset",false)){ResetLvl();g_tm=g_lvls[g_lvl].allow[0];}
    if(Btn(bx+PW/2+4,by,PW/2-4,26,g_sg?"Ghost:ON":"Ghost:OFF",g_sg))g_sg=!g_sg;
    by+=30;
    if(g_won){
        if(Btn(bx,by,PW-28,26,"Why did that work?",false,C_GOLD))g_showWhy=true;
        by+=30;
        if(Btn(bx,by,PW-28,26,"Real-World Connection",false,C_TEAL)){
            // Show real world card by going to a special state? We'll draw it overlay
        }
    }
}

void DrawFreeUI(){
    int bx=g_sw-PW+14,bw=PW-28,bh=24;
    int extraControls=4;
    int totalH=TM_N*(bh+3)+extraControls*(bh+5)+20;
    int by=g_sh-totalH;
    if(by<300)by=300;
    for(int i=0;i<TM_N;++i){
        if(Btn(bx,by+i*(bh+3),bw,bh,TMN[i],g_tm==(TM)i))SetMode((TM)i);
    }
    by+=TM_N*(bh+3)+10;
    if(Btn(bx,by,bw/2-4,bh,g_sd?"Det:ON":"Det:OFF",g_sd))g_sd=!g_sd;
    if(Btn(bx+bw/2+4,by,bw/2-4,bh,g_sg?"Ghost:ON":"Ghost:OFF",g_sg))g_sg=!g_sg;
    by+=bh+4;
    if(Btn(bx,by,bw,bh,g_comp?"Compose:ON":"Compose:OFF",g_comp)){
        g_comp=!g_comp;if(g_comp)g_cbase=g_cur;else g_cbase=Mat3::Identity();
    }
    by+=bh+4;
    if(Btn(bx,by,bw,bh,"Reset to Identity",false)){g_comp=false;g_cbase=Mat3::Identity();SetMode(TM_ID);}
    by+=bh+4;
    if(Btn(bx,by,bw,bh,"Back to Menu",false))g_app=AM_MENU;
    by+=bh+4;
    if(Btn(bx,by,bw,bh,"Open Composition Visualizer",false,C_HL))g_showComposeVis=true;
}

// ============================================================================
// MAIN
// ============================================================================
int main(){
    g_sw = 1400; g_sh = 900;
    InitWindow(g_sw, g_sh, "Linear Algebra Heist - Full Course");
    SetWindowState(FLAG_WINDOW_RESIZABLE);
    Recalc();
    SetTargetFPS(60);

    g_cur=g_tgt=g_start=Mat3::Identity();
    g_cbase=Mat3::Identity();

    while(!WindowShouldClose()){
        float dt=GetFrameTime();
        if(IsWindowResized())Recalc();
        if(IsKeyPressed(KEY_F11)){ToggleFullscreen();Recalc();}

        if(g_app==AM_LESSON){
            UpdateLesson();
        }else if(g_app==AM_RACE){
            UpdateRace();
        }else if(g_app==AM_FREE||g_app==AM_PUZZLE){
            if(g_at<1){g_at+=dt*g_as;if(g_at>1)g_at=1;g_cur=Lerp(g_start,g_tgt,g_at);}else g_cur=g_tgt;
            if(g_won)g_wt+=dt;
            UpdateTrails();

            if(IsKeyPressed(KEY_ONE))SetMode(TM_ID);
            if(IsKeyPressed(KEY_TWO))SetMode(TM_SCALE);
            if(IsKeyPressed(KEY_THREE))SetMode(TM_ROT);
            if(IsKeyPressed(KEY_FOUR))SetMode(TM_SHEARX);
            if(IsKeyPressed(KEY_FIVE))SetMode(TM_SHEARY);
            if(IsKeyPressed(KEY_SIX))SetMode(TM_REFX);
            if(IsKeyPressed(KEY_SEVEN))SetMode(TM_REFY);
            if(IsKeyPressed(KEY_EIGHT))SetMode(TM_REFO);
            if(IsKeyPressed(KEY_NINE))SetMode(TM_REFYX);
            if(IsKeyPressed(KEY_T))SetMode(TM_TRANS);
            if(IsKeyPressed(KEY_P))SetMode(TM_PROJX);
            if(IsKeyPressed(KEY_O))SetMode(TM_PROJY);
            if(IsKeyPressed(KEY_C))SetMode(TM_CUSTOM);
            if(IsKeyPressed(KEY_G))g_sg=!g_sg;
            if(IsKeyPressed(KEY_D))g_sd=!g_sd;

            if(g_tm==TM_CUSTOM){
                if(IsKeyPressed(KEY_UP))g_cr=(g_cr+2)%3;
                if(IsKeyPressed(KEY_DOWN))g_cr=(g_cr+1)%3;
                if(IsKeyPressed(KEY_LEFT))g_cc=(g_cc+2)%3;
                if(IsKeyPressed(KEY_RIGHT))g_cc=(g_cc+1)%3;
                float d=0;
                if(IsKeyPressed(KEY_EQUAL)||IsKeyPressed(KEY_KP_ADD))d=0.5f;
                if(IsKeyPressed(KEY_MINUS)||IsKeyPressed(KEY_KP_SUBTRACT))d=-0.5f;
                if(d!=0){g_tgt.m[g_cr][g_cc]+=d;g_start=g_cur;g_at=0;}
            }

            float w=GetMouseWheelMove();
            bool sh=IsKeyDown(KEY_LEFT_SHIFT)||IsKeyDown(KEY_RIGHT_SHIFT);
            if(w!=0&&g_tm!=TM_CUSTOM&&!g_won){
                if(sh){g_p2+=w*0.05f;g_p2=fmaxf(-2,fminf(2,g_p2));}
                else{g_p1+=w*0.05f;g_p1=fmaxf(-2,fminf(2,g_p1));}
                g_start=g_cur;g_at=0;BuildTgt();
            }

            // Anti-solution trigger: if player tries a wrong transform, show demo
            if(g_app==AM_PUZZLE&&!g_won&&!g_showAnti){
                const Puzzle& p=g_lvls[g_lvl];
                if(!Allow(g_tm,p)&&g_tm!=TM_CUSTOM){
                    g_showAnti=true;
                    g_antiTm=g_tm;
                }
            }
        }

        BeginDrawing();
        ClearBackground(C_BG);

        if(g_app==AM_MENU){
            DrawMenu();
        }else if(g_app==AM_LESSON){
            DrawRectangle(0,0,g_sw-PW,g_sh,C_BG);
            DrawGrid(Mat3::Identity());
            DrawLesson();
            DrawLessonPanel();
            int h=60,y=g_sh-h-10;
            DrawRectangle(10,y,380,h,{0,0,0,200});
            DrawRectangleLines(10,y,380,h,{60,60,80,255});
            DrawText("Lesson Controls:",20,y+5,16,C_HL);
            DrawText("Mouse Wheel: adjust parameter",20,y+26,14,C_TEXT);
            DrawText("Shift+Wheel: secondary adjust",20,y+42,14,C_TEXT);
        }else if(g_app==AM_RACE){
            DrawRace();
        }else if(g_app==AM_QUIZ){
            DrawQuiz();
        }else{
            DrawRectangle(0,0,g_sw-PW,g_sh,C_BG);
            DrawGrid(g_cur);
            if(g_app==AM_PUZZLE)DrawTgt(g_lvls[g_lvl].target);
            DrawDet(g_cur);
            DrawShape(g_cur);
            DrawBasis(g_cur);
            DrawTrails();
            DrawMouse(g_cur);

            if(g_app==AM_FREE){
                int h=130,y=g_sh-h-10;
                DrawRectangle(10,y,440,h,{0,0,0,200});
                DrawRectangleLines(10,y,440,h,{60,60,80,255});
                DrawText("Controls:",20,y+5,18,C_HL);
                DrawText("1-9: Transform   C: Custom   G: Ghost",20,y+28,15,C_TEXT);
                DrawText("T: Translate     D: Det      P/O: Project",20,y+47,15,C_TEXT);
                DrawText("Wheel: Param     Shift+Wheel: 2nd param",20,y+66,15,C_TEXT);
                DrawText("Custom: Arrows move, +/- adjust",20,y+85,15,C_TEXT);
            }else if(g_app==AM_PUZZLE&&!g_won){
                int h=70,y=g_sh-h-10;
                DrawRectangle(10,y,360,h,{0,0,0,200});
                DrawRectangleLines(10,y,360,h,{60,60,80,255});
                DrawText("Puzzle Controls:",20,y+5,16,C_HL);
                DrawText("Select transform, adjust with Mouse Wheel",20,y+26,14,C_TEXT);
                DrawText("Compose mode chains multiple transforms",20,y+44,14,C_TEXT);
            }

            if(g_won){
                float a=fminf(g_wt*2,1);
                DrawRectangle(0,0,g_sw,g_sh,{0,0,0,(unsigned char)(120*a)});
                const char* wt="HEIST SUCCESSFUL!";
                int tw=MeasureText(wt,50);
                DrawText(wt,g_sw/2-tw/2,g_sh/2-60,50,{80,255,120,(unsigned char)(255*a)});
                char b[64];sprintf(b,"Level %d Complete!",g_lvl+1);
                tw=MeasureText(b,28);
                DrawText(b,g_sw/2-tw/2,g_sh/2+10,28,{255,255,200,(unsigned char)(255*a)});
            }

            if(g_app==AM_PUZZLE){
                DrawMP(g_cur,g_sw-PW,90);
                DrawPuzzleUI();
            }else{
                DrawMP(g_cur,g_sw-PW,0);
                DrawFreeUI();
            }
        }

        // Overlays (drawn last, on top of everything)
        if(g_showWhy)DrawWhyPanel();
        if(g_showAnti)DrawAntiSolution();
        if(g_showComposeVis)DrawComposeVis();
        if(g_won&&g_wt>2.0f&&!g_showWhy){ /* auto-show real world card after 2 seconds? */ }

        DrawTip();
        EndDrawing();
    }
    CloseWindow();
    return 0;
}
