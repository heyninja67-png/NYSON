#include <android_native_app_glue.h>
#include <android/asset_manager.h>
#include <android/native_activity.h>
#include <android/input.h>
#include <android/log.h>
#include <jni.h>
#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/utsname.h>
#include <sys/wait.h>
#include <unistd.h>

#define TAG "NysonNative"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO,TAG,__VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR,TAG,__VA_ARGS__)
#define MAX_RECTS 128
#define MAX_NODES 128
#define MAX_FILES 128
#define EDITOR_CAP 8192

typedef struct { char id[64]; int x,y,w,h; } LayoutRect;
typedef struct { int x,y; char text[8]; } EditorGlyph;
typedef struct { int x,y,w,h; } EditorSelectionRect;
typedef struct { char id[64], type[24], text[256], style[64], action[96], binding[64], background[32], placeholder[128]; int enabled; } UiNode;
typedef struct {
    struct android_app *app;
    EGLDisplay display; EGLSurface surface; EGLContext context; EGLConfig config;
    int width,height,input_fd,output_fd;
    pid_t runner_pid;
    char line[8192]; size_t line_len;
    LayoutRect rects[MAX_RECTS]; int rect_count;
    UiNode nodes[MAX_NODES]; int node_count;
    char files[MAX_FILES][160]; int file_count;
    EditorGlyph editor_glyphs[EDITOR_CAP]; EditorSelectionRect editor_selections[EDITOR_CAP]; int editor_glyph_count,editor_selection_count,editor_has_content,editor_cursor_x,editor_cursor_y,editor_cursor_visible; char console_output[2048]; int focused;
    GLuint program; GLint color_loc;
} Host;
static Host *g_host = NULL;
static void send_event(Host *h,const char *event,const char *json);
static void send_viewport(Host *h);
static void handle_fs_command(Host *h, char *line);

static void safe_copy(char *out,size_t cap,const char *in){if(cap)snprintf(out,cap,"%s",in?in:"");}
static int mkdirs(const char *path){char b[1024];size_t n=strlen(path);if(n>=sizeof(b))return -1;memcpy(b,path,n+1);for(size_t i=1;i<n;i++)if(b[i]=='/'){b[i]=0;mkdir(b,0700);b[i]='/';}return mkdir(b,0700)==0||errno==EEXIST?0:-1;}
static int copy_asset_file(AAssetManager*m,const char*a,const char*d){AAsset*x=AAssetManager_open(m,a,AASSET_MODE_STREAMING);if(!x)return -1;char parent[1024];safe_copy(parent,sizeof(parent),d);char*s=strrchr(parent,'/');if(s){*s=0;mkdirs(parent);}FILE*f=fopen(d,"wb");if(!f){AAsset_close(x);return -1;}char b[16384];int n;while((n=AAsset_read(x,b,sizeof(b)))>0){if(fwrite(b,1,(size_t)n,f)!=(size_t)n){fclose(f);AAsset_close(x);return -1;}}fclose(f);AAsset_close(x);return 0;}
static int copy_asset_tree(AAssetManager*m,const char*a,const char*d){AAssetDir*dir=AAssetManager_openDir(m,a);if(!dir)return copy_asset_file(m,a,d);const char*n;int copied=0;mkdirs(d);while((n=AAssetDir_getNextFileName(dir))){char ca[1024],cd[1024];snprintf(ca,sizeof(ca),"%s/%s",a,n);snprintf(cd,sizeof(cd),"%s/%s",d,n);AAsset*probe=AAssetManager_open(m,ca,AASSET_MODE_BUFFER);if(probe){AAsset_close(probe);if(copy_asset_file(m,ca,cd)==0)copied++;}else if(copy_asset_tree(m,ca,cd)==0)copied++;}AAssetDir_close(dir);return copied?0:-1;}
static int start_runner(Host*h){
    const char*root=h->app->activity->internalDataPath;
    char src[1024],apps[1024],exe[1024];
    struct utsname u;
    const char*abi="arm64-v8a";
    if(uname(&u)==0&&strstr(u.machine,"x86_64"))abi="x86_64";
    snprintf(src,sizeof(src),"%s/src",root);
    snprintf(apps,sizeof(apps),"%s/apps",root);

    JavaVM*vm=h->app->activity->vm;
    JNIEnv*env=NULL;
    int attached=0;
    jint env_status=(*vm)->GetEnv(vm,(void**)&env,JNI_VERSION_1_6);
    if(env_status==JNI_EDETACHED){
        if((*vm)->AttachCurrentThread(vm,&env,NULL)!=JNI_OK){
            LOGE("Cannot attach NativeActivity thread to JVM");
            return -1;
        }
        attached=1;
    }else if(env_status!=JNI_OK){
        LOGE("GetEnv failed while starting Nyson runner: %d",env_status);
        return -1;
    }

    jobject activity=h->app->activity->clazz;
    jclass ac=(*env)->GetObjectClass(env,activity);
    jmethodID getInfo=ac?(*env)->GetMethodID(env,ac,"getApplicationInfo","()Landroid/content/pm/ApplicationInfo;"):NULL;
    jobject info=getInfo?(*env)->CallObjectMethod(env,activity,getInfo):NULL;
    jclass ic=info?(*env)->GetObjectClass(env,info):NULL;
    jfieldID field=ic?(*env)->GetFieldID(env,ic,"nativeLibraryDir","Ljava/lang/String;"):NULL;
    jstring dir=field?(jstring)(*env)->GetObjectField(env,info,field):NULL;
    const char*libdir=dir?(*env)->GetStringUTFChars(env,dir,NULL):NULL;
    if(!libdir||(*env)->ExceptionCheck(env)){
        if((*env)->ExceptionCheck(env))(*env)->ExceptionClear(env);
        LOGE("Cannot resolve Android nativeLibraryDir for Nyson runtime");
        if(libdir&&dir)(*env)->ReleaseStringUTFChars(env,dir,libdir);
        if(dir)(*env)->DeleteLocalRef(env,dir);
        if(ic)(*env)->DeleteLocalRef(env,ic);
        if(info)(*env)->DeleteLocalRef(env,info);
        if(ac)(*env)->DeleteLocalRef(env,ac);
        if(attached)(*vm)->DetachCurrentThread(vm);
        return -1;
    }
    snprintf(exe,sizeof(exe),"%s/libnyson.so",libdir);
    (*env)->ReleaseStringUTFChars(env,dir,libdir);
    if(dir)(*env)->DeleteLocalRef(env,dir);
    if(ic)(*env)->DeleteLocalRef(env,ic);
    if(info)(*env)->DeleteLocalRef(env,info);
    if(ac)(*env)->DeleteLocalRef(env,ac);
    if(attached)(*vm)->DetachCurrentThread(vm);

    AAssetManager*m=h->app->activity->assetManager;
    if(copy_asset_tree(m,"src",src)||copy_asset_tree(m,"apps",apps)){
        LOGE("Nyson source asset extraction failed");
        return -1;
    }
    if(access(exe,X_OK)!=0){
        LOGE("Nyson executable unavailable at %s: %s",exe,strerror(errno));
        return -1;
    }
    int to[2],from[2];
    if(pipe(to)||pipe(from)){
        LOGE("pipe failed: %s",strerror(errno));
        return -1;
    }
    pid_t child=fork();
    if(child<0){
        LOGE("fork failed: %s",strerror(errno));
        close(to[0]);close(to[1]);close(from[0]);close(from[1]);
        return -1;
    }
    if(child==0){
        dup2(to[0],STDIN_FILENO);
        dup2(from[1],STDOUT_FILENO);
        close(to[0]);close(to[1]);close(from[0]);close(from[1]);
        chdir(root);
        execl(exe,"nyson","eval","apps/studio/runner.nys",(char*)NULL);
        _exit(127);
    }
    close(to[0]);close(from[1]);
    h->input_fd=to[1];
    h->output_fd=from[0];
    h->runner_pid=child;
    fcntl(h->output_fd,F_SETFL,O_NONBLOCK);
    LOGI("Nyson bootstrap runner started pid=%d abi=%s",child,abi);
    return 0;
}

static LayoutRect* find_rect(Host*h,const char*id){for(int i=0;i<h->rect_count;i++)if(!strcmp(h->rects[i].id,id))return &h->rects[i];return NULL;}
static void json_decode(const char*src,char*out,size_t cap){size_t j=0;const char*p=src;if(*p=='"')p++;while(*p&&*p!='"'&&j+1<cap){if(*p=='\\'&&p[1]){p++;switch(*p){case 'n':out[j++]='\n';break;case 'r':out[j++]='\r';break;case 't':out[j++]='\t';break;default:out[j++]=*p;break;}p++;}else out[j++]=*p++;}out[j]=0;}
static UiNode* find_node(Host*h,const char*id){for(int i=0;i<h->node_count;i++)if(!strcmp(h->nodes[i].id,id))return &h->nodes[i];return NULL;}
static void set_node_property(UiNode*n,const char*key,const char*raw){char value[512];json_decode(raw,value,sizeof(value));if(!strcmp(key,"text"))safe_copy(n->text,sizeof(n->text),value);else if(!strcmp(key,"style"))safe_copy(n->style,sizeof(n->style),value);else if(!strcmp(key,"action"))safe_copy(n->action,sizeof(n->action),value);else if(!strcmp(key,"textBinding"))safe_copy(n->binding,sizeof(n->binding),value);else if(!strcmp(key,"background"))safe_copy(n->background,sizeof(n->background),value);else if(!strcmp(key,"placeholder"))safe_copy(n->placeholder,sizeof(n->placeholder),value);else if(!strcmp(key,"enabled"))n->enabled=strcmp(value,"false")!=0;}
static void protocol(Host*h,char*line){if(!strncmp(line,"FOCUS\t",6)){h->focused=!strcmp(line+6,"source-editor");if(h->focused)ANativeActivity_showSoftInput(h->app->activity,ANATIVEACTIVITY_SHOW_SOFT_INPUT_IMPLICIT);return;}
 if(!strncmp(line,"EDITOR_BEGIN\t",13)){h->editor_glyph_count=0;h->editor_selection_count=0;h->editor_has_content=atoi(line+13)>0;h->editor_cursor_visible=0;return;}
 if(!strncmp(line,"EDITOR_GLYPH\t",13)){char*first=line+13;char*t1=strchr(first,'\t');if(!t1)return;*t1=0;char*second=t1+1;char*t2=strchr(second,'\t');if(!t2)return;*t2=0;if(h->editor_glyph_count<EDITOR_CAP){EditorGlyph*g=&h->editor_glyphs[h->editor_glyph_count++];g->x=atoi(first);g->y=atoi(second);json_decode(t2+1,g->text,sizeof(g->text));}return;}
 if(!strncmp(line,"EDITOR_SELECTION\t",17)){if(h->editor_selection_count<EDITOR_CAP){EditorSelectionRect*s=&h->editor_selections[h->editor_selection_count++];sscanf(line+17,"%d\t%d\t%d\t%d",&s->x,&s->y,&s->w,&s->h);}return;}
 if(!strncmp(line,"EDITOR_CURSOR\t",14)){sscanf(line+14,"%d\t%d",&h->editor_cursor_x,&h->editor_cursor_y);h->editor_cursor_visible=1;return;}
 if(!strcmp(line,"EDITOR_END"))return;
if(!strncmp(line,"PICK_DIRECTORY\t",15)||!strncmp(line,"FS_LIST\t",8)||!strncmp(line,"FS_READ\t",8)||!strncmp(line,"FS_WRITE\t",9)){handle_fs_command(h,line);return;}if(!strcmp(line,"READY")){LOGI("Nyson runtime READY");send_viewport(h);return;}if(!strncmp(line,"NODE\t",5)){char*id=line+5;char*t1=strchr(id,'\t');if(!t1)return;*t1=0;char*type=t1+1;char*t2=strchr(type,'\t');if(t2)*t2=0;UiNode*n=find_node(h,id);if(!n&&h->node_count<MAX_NODES){n=&h->nodes[h->node_count++];memset(n,0,sizeof(*n));safe_copy(n->id,sizeof(n->id),id);n->enabled=1;}if(n)safe_copy(n->type,sizeof(n->type),type);return;}if(!strncmp(line,"PROP\t",5)){char*id=line+5;char*t1=strchr(id,'\t');if(!t1)return;*t1=0;char*key=t1+1;char*t2=strchr(key,'\t');if(!t2)return;*t2=0;UiNode*n=find_node(h,id);if(n)set_node_property(n,key,t2+1);return;}if(!strncmp(line,"LAYOUT\t",7)){char id[64];int x,y,w,hh;if(sscanf(line+7,"%63[^\t]\t%d\t%d\t%d\t%d",id,&x,&y,&w,&hh)==5){LayoutRect*r=find_rect(h,id);if(!r&&h->rect_count<MAX_RECTS){r=&h->rects[h->rect_count++];safe_copy(r->id,sizeof(r->id),id);}if(r){r->x=x;r->y=y;r->w=w;r->h=hh;}}return;}if(!strcmp(line,"FILES_BEGIN")){h->file_count=0;return;}if(!strncmp(line,"FILE\t",5)){char name[160],path[512];if(sscanf(line+5,"%159[^\t]\t%511s",name,path)==2&&h->file_count<MAX_FILES)safe_copy(h->files[h->file_count++],sizeof(h->files[0]),name);return;}if(!strncmp(line,"BIND\t",5)){char*name=line+5;char*tab=strchr(name,'\t');if(!tab)return;*tab=0;char value[EDITOR_CAP];json_decode(tab+1,value,sizeof(value));if(!strcmp(name,"consoleOutput"))safe_copy(h->console_output,sizeof(h->console_output),value);else for(int i=0;i<h->node_count;i++)if(!strcmp(h->nodes[i].binding,name))safe_copy(h->nodes[i].text,sizeof(h->nodes[i].text),value);return;}if(!strncmp(line,"EFFECT\t",7))LOGI("Nyson effect: %s",line+7);if(!strncmp(line,"ERROR",5))LOGE("Nyson runtime: %s",line);}
static void read_runner(Host*h){if(h->output_fd<0)return;char b[4096];ssize_t n;while((n=read(h->output_fd,b,sizeof(b)))>0)for(ssize_t i=0;i<n;i++){if(b[i]=='\n'){h->line[h->line_len]=0;protocol(h,h->line);h->line_len=0;}else if(h->line_len+1<sizeof(h->line))h->line[h->line_len++]=b[i];else h->line_len=0;}}
static void send_event(Host*h,const char*event,const char*json){if(h->input_fd<0)return;char b[EDITOR_CAP+256];int n=snprintf(b,sizeof(b),"EVENT\t%s\t%s\n",event,json?json:"{}");if(n>0&&(size_t)n<sizeof(b))write(h->input_fd,b,(size_t)n);}
static JNIEnv* bridge_env(Host*h,int*attached){JNIEnv*env=NULL;*attached=0;jint rc=(*h->app->activity->vm)->GetEnv(h->app->activity->vm,(void**)&env,JNI_VERSION_1_6);if(rc==JNI_EDETACHED){if((*h->app->activity->vm)->AttachCurrentThread(h->app->activity->vm,&env,NULL)!=JNI_OK)return NULL;*attached=1;}else if(rc!=JNI_OK)return NULL;return env;}
static int key_unicode(Host*h,AInputEvent*event){int attached=0;JNIEnv*env=bridge_env(h,&attached);if(!env)return 0;jclass cls=(*env)->FindClass(env,"android/view/KeyCharacterMap");jmethodID load=(*env)->GetStaticMethodID(env,cls,"load","(I)Landroid/view/KeyCharacterMap;");jobject map=(*env)->CallStaticObjectMethod(env,cls,load,AInputEvent_getDeviceId(event));jmethodID get=(*env)->GetMethodID(env,cls,"get","(II)I");jint value=map?(*env)->CallIntMethod(env,map,get,AKeyEvent_getKeyCode(event),AKeyEvent_getMetaState(event)):0;if((*env)->ExceptionCheck(env)){(*env)->ExceptionClear(env);value=0;}if(map)(*env)->DeleteLocalRef(env,map);if(attached)(*h->app->activity->vm)->DetachCurrentThread(h->app->activity->vm);return value;}
static jclass bridge_class(JNIEnv*env,jobject activity){jclass activityClass=(*env)->GetObjectClass(env,activity);jclass classClass=(*env)->FindClass(env,"java/lang/Class");jmethodID getLoader=(*env)->GetMethodID(env,classClass,"getClassLoader","()Ljava/lang/ClassLoader;");jobject loader=(*env)->CallObjectMethod(env,activityClass,getLoader);jclass loaderClass=(*env)->FindClass(env,"java/lang/ClassLoader");jmethodID load=(*env)->GetMethodID(env,loaderClass,"loadClass","(Ljava/lang/String;)Ljava/lang/Class;");jstring name=(*env)->NewStringUTF(env,"org.nyson.studio.NysonSafBridgeActivity");jobject result=(*env)->CallObjectMethod(env,loader,load,name);(*env)->DeleteLocalRef(env,name);return (jclass)result;}
static void json_escape(const char*src,char*out,size_t cap){size_t j=0;for(size_t i=0;src[i]&&j+3<cap;i++){char c=src[i];if(c=='"'||c=='\\'){out[j++]='\\';out[j++]=c;}else if(c=='\n'){out[j++]='\\';out[j++]='n';}else if(c=='\r'){out[j++]='\\';out[j++]='r';}else out[j++]=c;}out[j]=0;}
static void handle_fs_command(Host*h,char*line){int attached=0;JNIEnv*env=bridge_env(h,&attached);if(!env){LOGE("Cannot attach JNI for SAF bridge");return;}jclass cls=bridge_class(env,h->app->activity->clazz);if((*env)->ExceptionCheck(env)){(*env)->ExceptionDescribe(env);(*env)->ExceptionClear(env);}if(!cls){LOGE("SAF bridge class not found");goto done;}
 if(!strncmp(line,"PICK_DIRECTORY\t",15)){const char*callback=line+15;jmethodID m=(*env)->GetStaticMethodID(env,cls,"launchPicker","(Landroid/app/Activity;Ljava/lang/String;)V");jstring cb=(*env)->NewStringUTF(env,callback);if(m)(*env)->CallStaticVoidMethod(env,cls,m,h->app->activity->clazz,cb);(*env)->DeleteLocalRef(env,cb);}
 else {char *first=strchr(line,'\t');if(!first)goto done;char *path=first+1;char *second=strchr(path,'\t');if(!second)goto done;*second=0;char *arg=second+1;char *callback=NULL;char *contents=NULL;if(!strncmp(line,"FS_WRITE\t",9)){char *third=strrchr(arg,'\t');if(!third)goto done;*third=0;contents=arg;callback=third+1;}else callback=arg;
 jstring jpath=(*env)->NewStringUTF(env,path);jobject result=NULL;jmethodID method=NULL;
 if(!strncmp(line,"FS_LIST\t",8))method=(*env)->GetStaticMethodID(env,cls,"listDirectory","(Landroid/app/Activity;Ljava/lang/String;)Ljava/lang/String;");
 else if(!strncmp(line,"FS_READ\t",8))method=(*env)->GetStaticMethodID(env,cls,"readFile","(Landroid/app/Activity;Ljava/lang/String;)Ljava/lang/String;");
 else if(!strncmp(line,"FS_WRITE\t",9)){char decoded[EDITOR_CAP];json_decode(contents,decoded,sizeof(decoded));jstring jcontents=(*env)->NewStringUTF(env,decoded);method=(*env)->GetStaticMethodID(env,cls,"writeFile","(Landroid/app/Activity;Ljava/lang/String;Ljava/lang/String;)Ljava/lang/String;");if(method)result=(*env)->CallStaticObjectMethod(env,cls,method,h->app->activity->clazz,jpath,jcontents);(*env)->DeleteLocalRef(env,jcontents);}
 else goto done;
 if(method&&!result)result=(*env)->CallStaticObjectMethod(env,cls,method,h->app->activity->clazz,jpath);
 if((*env)->ExceptionCheck(env)){(*env)->ExceptionDescribe(env);(*env)->ExceptionClear(env);}
 if(result){const char*json=(*env)->GetStringUTFChars(env,(jstring)result,NULL);if(json){send_event(h,callback,json);(*env)->ReleaseStringUTFChars(env,(jstring)result,json);}(*env)->DeleteLocalRef(env,result);}
 (*env)->DeleteLocalRef(env,jpath);
 }
 done: if((*env)->ExceptionCheck(env))(*env)->ExceptionClear(env);if(attached)(*h->app->activity->vm)->DetachCurrentThread(h->app->activity->vm);
}
JNIEXPORT void JNICALL Java_org_nyson_studio_NysonSafBridgeActivity_nativeDirectorySelected(JNIEnv*env,jclass clazz,jstring uri,jstring callback){(void)clazz;if(!g_host)return;const char*u=(*env)->GetStringUTFChars(env,uri,NULL);const char*c=(*env)->GetStringUTFChars(env,callback,NULL);char escaped[2048],payload[2300];json_escape(u?u:"",escaped,sizeof(escaped));snprintf(payload,sizeof(payload),"{\"path\":\"%s\"}",escaped);if(c&&c[0])send_event(g_host,c,payload);if(u)(*env)->ReleaseStringUTFChars(env,uri,u);if(c)(*env)->ReleaseStringUTFChars(env,callback,c);}
static void send_viewport(Host*h){if(h->width<=0||h->height<=0)return;char json[96];snprintf(json,sizeof(json),"{\"width\":%d,\"height\":%d}",h->width,h->height);send_event(h,"ApplicationViewportChanged",json);}

static void egl_destroy(Host*h){if(h->display!=EGL_NO_DISPLAY){eglMakeCurrent(h->display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);if(h->context!=EGL_NO_CONTEXT)eglDestroyContext(h->display,h->context);if(h->surface!=EGL_NO_SURFACE)eglDestroySurface(h->display,h->surface);eglTerminate(h->display);}h->display=EGL_NO_DISPLAY;h->surface=EGL_NO_SURFACE;h->context=EGL_NO_CONTEXT;}
static int egl_init(Host*h){const EGLint a[]={EGL_RENDERABLE_TYPE,EGL_OPENGL_ES2_BIT,EGL_SURFACE_TYPE,EGL_WINDOW_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_NONE};const EGLint ca[]={EGL_CONTEXT_CLIENT_VERSION,2,EGL_NONE};EGLint n,fmt;h->display=eglGetDisplay(EGL_DEFAULT_DISPLAY);if(h->display==EGL_NO_DISPLAY||!eglInitialize(h->display,0,0))return -1;if(!eglChooseConfig(h->display,a,&h->config,1,&n)||!n)return -1;eglGetConfigAttrib(h->display,h->config,EGL_NATIVE_VISUAL_ID,&fmt);ANativeWindow_setBuffersGeometry(h->app->window,0,0,fmt);h->surface=eglCreateWindowSurface(h->display,h->config,h->app->window,NULL);h->context=eglCreateContext(h->display,h->config,EGL_NO_CONTEXT,ca);if(h->surface==EGL_NO_SURFACE||h->context==EGL_NO_CONTEXT||!eglMakeCurrent(h->display,h->surface,h->surface,h->context))return -1;eglQuerySurface(h->display,h->surface,EGL_WIDTH,&h->width);eglQuerySurface(h->display,h->surface,EGL_HEIGHT,&h->height);const char*vs="attribute vec2 p;void main(){gl_Position=vec4(p,0.0,1.0);}";const char*fs="precision mediump float;uniform vec4 c;void main(){gl_FragColor=c;}";GLuint v=glCreateShader(GL_VERTEX_SHADER),f=glCreateShader(GL_FRAGMENT_SHADER);glShaderSource(v,1,&vs,NULL);glCompileShader(v);glShaderSource(f,1,&fs,NULL);glCompileShader(f);h->program=glCreateProgram();glAttachShader(h->program,v);glAttachShader(h->program,f);glBindAttribLocation(h->program,0,"p");glLinkProgram(h->program);glDeleteShader(v);glDeleteShader(f);h->color_loc=glGetUniformLocation(h->program,"c");return 0;}
static void draw_rect(Host*h,int x,int y,int w,int hh,float r,float g,float b){if(w<=0||hh<=0||h->width<=0||h->height<=0)return;float l=2.0f*x/h->width-1.0f,rr=2.0f*(x+w)/h->width-1.0f,t=1.0f-2.0f*y/h->height,bb=1.0f-2.0f*(y+hh)/h->height;GLfloat v[]={l,t,rr,t,l,bb,rr,bb};glUseProgram(h->program);glUniform4f(h->color_loc,r,g,b,1);glEnableVertexAttribArray(0);glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,0,v);glDrawArrays(GL_TRIANGLE_STRIP,0,4);glDisableVertexAttribArray(0);}
static const unsigned char* glyph(char c){static const unsigned char g[26][7]={{14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},{30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},{14,17,16,23,17,17,15},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},{7,2,2,2,18,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},{17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},{30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},{15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},{17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},{17,17,10,4,4,4,4},{31,1,2,4,8,16,31}};static const unsigned char q[7]={14,17,1,2,4,0,4};if(c>='a'&&c<='z')c-=32;return c>='A'&&c<='Z'?g[c-'A']:q;}
static void draw_text(Host*h,const char*s,int x,int y,int scale){for(int i=0;s&&s[i];i++){const unsigned char*p=glyph(s[i]);for(int a=0;a<7;a++)for(int b=0;b<5;b++)if(p[a]&(1<<(4-b)))draw_rect(h,x+b*scale,y+a*scale,scale,scale,.82f,.87f,.95f);x+=6*scale;}}
static void draw_editor(Host*h,LayoutRect*r){(void)r;for(int i=0;i<h->editor_selection_count;i++){EditorSelectionRect*s=&h->editor_selections[i];draw_rect(h,s->x,s->y,s->w,s->h,.13f,.29f,.49f);}for(int i=0;i<h->editor_glyph_count;i++){EditorGlyph*g=&h->editor_glyphs[i];draw_text(h,g->text,g->x,g->y,2);}if(h->focused&&h->editor_cursor_visible)draw_rect(h,h->editor_cursor_x,h->editor_cursor_y,2,16,.25f,.72f,1);}
static void draw_frame(Host*h){if(h->display==EGL_NO_DISPLAY||h->surface==EGL_NO_SURFACE)return;glViewport(0,0,h->width,h->height);glClearColor(.035f,.051f,.086f,1);glClear(GL_COLOR_BUFFER_BIT);for(int i=0;i<h->node_count;i++){UiNode*n=&h->nodes[i];LayoutRect*r=find_rect(h,n->id);if(!r)continue;if(n->background[0]=='#'&&strlen(n->background)==7){unsigned int rgb=(unsigned int)strtoul(n->background+1,NULL,16);draw_rect(h,r->x,r->y,r->w,r->h,((rgb>>16)&255)/255.0f,((rgb>>8)&255)/255.0f,(rgb&255)/255.0f);}else if(!strcmp(n->type,"button"))draw_rect(h,r->x+2,r->y+2,r->w-4,r->h-4,n->enabled?.10f:.07f,n->enabled?.15f:.09f,n->enabled?.23f:.13f);else if(!strcmp(n->type,"editor"))draw_rect(h,r->x,r->y,r->w,r->h,.025f,.037f,.063f);else if(!strcmp(n->type,"console")||!strcmp(n->type,"list"))draw_rect(h,r->x,r->y,r->w,r->h,.063f,.09f,.145f);if(!strcmp(n->type,"text")||!strcmp(n->type,"button")){if(n->text[0])draw_text(h,n->text,r->x+8,r->y+8,1);}else if(!strcmp(n->type,"editor")){if(h->editor_has_content)draw_editor(h,r);else if(n->placeholder[0])draw_text(h,n->placeholder,r->x+12,r->y+14,1);}else if(!strcmp(n->type,"console")){draw_text(h,h->console_output,r->x+8,r->y+8,1);}else if(!strcmp(n->type,"list")){int y=r->y+8;for(int j=0;j<h->file_count&&y<r->y+r->h-8;j++,y+=20)draw_text(h,h->files[j],r->x+8,y,1);}}eglSwapBuffers(h->display,h->surface);}
static void on_command(struct android_app*a,int32_t cmd){Host*h=a->userData;switch(cmd){case APP_CMD_INIT_WINDOW:if(a->window&&egl_init(h)==0){LOGI("Native surface %dx%d",h->width,h->height);send_viewport(h);}else LOGE("EGL init failed");break;case APP_CMD_TERM_WINDOW:egl_destroy(h);break;case APP_CMD_WINDOW_RESIZED:if(h->display!=EGL_NO_DISPLAY){eglQuerySurface(h->display,h->surface,EGL_WIDTH,&h->width);eglQuerySurface(h->display,h->surface,EGL_HEIGHT,&h->height);send_viewport(h);}break;default:break;}}
static int on_input(struct android_app*a,AInputEvent*e){Host*h=a->userData;if(AInputEvent_getType(e)==AINPUT_EVENT_TYPE_MOTION){if((AMotionEvent_getAction(e)&AMOTION_EVENT_ACTION_MASK)==AMOTION_EVENT_ACTION_UP){char payload[96];snprintf(payload,sizeof(payload),"{\"x\":%d,\"y\":%d}",(int)AMotionEvent_getX(e,0),(int)AMotionEvent_getY(e,0));send_event(h,"PointerPressed",payload);return 1;}return 1;}
 if(AInputEvent_getType(e)==AINPUT_EVENT_TYPE_KEY&&AKeyEvent_getAction(e)==AKEY_EVENT_ACTION_DOWN&&h->focused){
  int k=AKeyEvent_getKeyCode(e),meta=AKeyEvent_getMetaState(e),cp=key_unicode(h,e);
  const char*key="OTHER";char raw[8]={0},escaped[32],payload[256];
  if((meta&AMETA_CTRL_ON)&&k==AKEYCODE_Z)key="UNDO";
  else if((meta&AMETA_CTRL_ON)&&k==AKEYCODE_Y)key="REDO";
  else if(k==AKEYCODE_DEL)key="BACKSPACE";
  else if(k==AKEYCODE_FORWARD_DEL)key="DELETE";
  else if(k==AKEYCODE_DPAD_LEFT)key="LEFT";
  else if(k==AKEYCODE_DPAD_RIGHT)key="RIGHT";
  else if(k==AKEYCODE_MOVE_HOME)key="HOME";
  else if(k==AKEYCODE_MOVE_END)key="END";
  else if(k==AKEYCODE_ENTER){key="TEXT";safe_copy(raw,sizeof(raw),"\n");}
  else if(k==AKEYCODE_TAB){key="TEXT";safe_copy(raw,sizeof(raw),"    ");}
  else if(cp>0){
    key="TEXT";
    if(cp<0x80){raw[0]=(char)cp;}
    else if(cp<0x800){raw[0]=(char)(0xC0|(cp>>6));raw[1]=(char)(0x80|(cp&0x3F));}
    else if(cp<0x10000){raw[0]=(char)(0xE0|(cp>>12));raw[1]=(char)(0x80|((cp>>6)&0x3F));raw[2]=(char)(0x80|(cp&0x3F));}
    else{raw[0]=(char)(0xF0|(cp>>18));raw[1]=(char)(0x80|((cp>>12)&0x3F));raw[2]=(char)(0x80|((cp>>6)&0x3F));raw[3]=(char)(0x80|(cp&0x3F));}
  }else return 0;
  json_escape(raw,escaped,sizeof(escaped));
  snprintf(payload,sizeof(payload),"{\"key\":\"%s\",\"text\":\"%s\",\"shift\":%s,\"ctrl\":%s}",key,escaped,(meta&AMETA_SHIFT_ON)?"true":"false",(meta&AMETA_CTRL_ON)?"true":"false");
  send_event(h,"EditorKeyPressed",payload);
  return 1;
 }
 return 0;
}
 if(AInputEvent_getType(e)==AINPUT_EVENT_TYPE_KEY&&AKeyEvent_getAction(e)==AKEY_EVENT_ACTION_DOWN){
  int k=AKeyEvent_getKeyCode(e),meta=AKeyEvent_getMetaState(e),cp=key_unicode(h,e);
  const char*key="OTHER";char raw[8]={0},escaped[32],payload[256];
  if((meta&AMETA_CTRL_ON)&&k==AKEYCODE_Z)key="UNDO";
  else if((meta&AMETA_CTRL_ON)&&k==AKEYCODE_Y)key="REDO";
  else if(k==AKEYCODE_DEL)key="BACKSPACE";
  else if(k==AKEYCODE_FORWARD_DEL)key="DELETE";
  else if(k==AKEYCODE_DPAD_LEFT)key="LEFT";
  else if(k==AKEYCODE_DPAD_RIGHT)key="RIGHT";
  else if(k==AKEYCODE_MOVE_HOME)key="HOME";
  else if(k==AKEYCODE_MOVE_END)key="END";
  else if(k==AKEYCODE_ENTER){key="TEXT";safe_copy(raw,sizeof(raw),"\n");}
  else if(k==AKEYCODE_TAB){key="TEXT";safe_copy(raw,sizeof(raw),"    ");}
  else if(cp>0){
    key="TEXT";
    if(cp<0x80){raw[0]=(char)cp;}
    else if(cp<0x800){raw[0]=(char)(0xC0|(cp>>6));raw[1]=(char)(0x80|(cp&0x3F));}
    else if(cp<0x10000){raw[0]=(char)(0xE0|(cp>>12));raw[1]=(char)(0x80|((cp>>6)&0x3F));raw[2]=(char)(0x80|(cp&0x3F));}
    else{raw[0]=(char)(0xF0|(cp>>18));raw[1]=(char)(0x80|((cp>>12)&0x3F));raw[2]=(char)(0x80|((cp>>6)&0x3F));raw[3]=(char)(0x80|(cp&0x3F));}
  }else return 0;
  json_escape(raw,escaped,sizeof(escaped));
  snprintf(payload,sizeof(payload),"{\"key\":\"%s\",\"text\":\"%s\",\"shift\":%s,\"ctrl\":%s}",key,escaped,(meta&AMETA_SHIFT_ON)?"true":"false",(meta&AMETA_CTRL_ON)?"true":"false");
  send_event(h,"EditorKeyPressed",payload);
  return 1;
 }
 return 0;
}
void android_main(struct android_app*a){app_dummy();Host h;memset(&h,0,sizeof(h));h.app=a;g_host=&h;h.display=EGL_NO_DISPLAY;h.surface=EGL_NO_SURFACE;h.context=EGL_NO_CONTEXT;h.input_fd=h.output_fd=-1;h.runner_pid=-1;a->userData=&h;a->onAppCmd=on_command;a->onInputEvent=on_input;start_runner(&h);while(!a->destroyRequested){int events;struct android_poll_source*source;int timeout=h.output_fd>=0?16:-1;while(ALooper_pollOnce(timeout,NULL,&events,(void**)&source)>=0){if(source)source->process(a,source);if(a->destroyRequested)break;timeout=0;}read_runner(&h);draw_frame(&h);}if(h.input_fd>=0){write(h.input_fd,"QUIT\n",5);close(h.input_fd);}if(h.runner_pid>0){int s;if(waitpid(h.runner_pid,&s,WNOHANG)==0){kill(h.runner_pid,SIGTERM);waitpid(h.runner_pid,&s,0);}}if(h.output_fd>=0)close(h.output_fd);egl_destroy(&h);}
