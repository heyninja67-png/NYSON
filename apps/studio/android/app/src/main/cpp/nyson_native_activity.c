#include <android_native_app_glue.h>
#include <android/asset_manager.h>
#include <android/native_activity.h>
#include <android/input.h>
#include <android/log.h>
#include <jni.h>
#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include <errno.h>
#include <math.h>
#include <dlfcn.h>
#include <fcntl.h>
#include <signal.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/utsname.h>
#include <sys/wait.h>
#include <unistd.h>
#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"

#define TAG "NysonNative"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO,TAG,__VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR,TAG,__VA_ARGS__)
#define HOST_IO_CAP 8192

typedef struct { int kind,x,y,w,h,scale; char color[32],font[8],text[512]; } DrawCommand;
typedef struct {
    struct android_app *app;
    EGLDisplay display; EGLSurface surface; EGLContext context; EGLConfig config;
    int width,height,input_fd,output_fd;
    pthread_t runner_thread;
    int runner_thread_started;
    int runner_exit_reported;
    volatile int runner_done;
    int runner_status;
    int (*runtime_main)(int,char**);
    char line[8192]; size_t line_len;
    DrawCommand draw_commands[512]; int draw_count;
    int focused;
    int runner_error;
    char runner_error_text[160];
    GLuint program; GLint color_loc; GLuint text_program,text_font,text_mono; GLint text_color_loc,text_sampler_loc; stbtt_bakedchar font_chars[224],mono_chars[224]; int fonts_ready,ready_received;
} Host;
static Host *g_host = NULL;
static void send_event(Host *h,const char *event,const char *json);
static void send_viewport(Host *h);
static void handle_fs_command(Host *h, char *line);

static void safe_copy(char *out,size_t cap,const char *in){if(cap)snprintf(out,cap,"%s",in?in:"");}
static int mkdirs(const char *path){char b[1024];size_t n=strlen(path);if(n>=sizeof(b))return -1;memcpy(b,path,n+1);for(size_t i=1;i<n;i++)if(b[i]=='/'){b[i]=0;mkdir(b,0700);b[i]='/';}return mkdir(b,0700)==0||errno==EEXIST?0:-1;}
static int copy_asset_file(AAssetManager*m,const char*a,const char*d){AAsset*x=AAssetManager_open(m,a,AASSET_MODE_STREAMING);if(!x)return -1;char parent[1024];safe_copy(parent,sizeof(parent),d);char*s=strrchr(parent,'/');if(s){*s=0;mkdirs(parent);}FILE*f=fopen(d,"wb");if(!f){AAsset_close(x);return -1;}char b[16384];int n;while((n=AAsset_read(x,b,sizeof(b)))>0){if(fwrite(b,1,(size_t)n,f)!=(size_t)n){fclose(f);AAsset_close(x);return -1;}}fclose(f);AAsset_close(x);return 0;}
static int copy_asset_manifest(AAssetManager*m,const char*manifest,const char*root){
    char version[128]={0},marker[1024],installed[128]={0};
    AAsset*version_asset=AAssetManager_open(m,"nyson-assets.version",AASSET_MODE_BUFFER);
    if(version_asset){
        int n=AAsset_read(version_asset,version,sizeof(version)-1);
        if(n>0)version[n]=0;
        AAsset_close(version_asset);
        while(version[0]&&(version[strlen(version)-1]=='\n'||version[strlen(version)-1]=='\r'))version[strlen(version)-1]=0;
    }
    snprintf(marker,sizeof(marker),"%s/.nyson-assets-version",root);
    if(version[0]){
        FILE*cached=fopen(marker,"r");
        if(cached){
            if(fgets(installed,sizeof(installed),cached))installed[strcspn(installed,"\r\n")]=0;
            fclose(cached);
            if(strcmp(version,installed)==0){
                LOGI("Nyson source asset cache hit; extraction skipped");
                return 0;
            }
        }
    }
    AAsset*a=AAssetManager_open(m,manifest,AASSET_MODE_STREAMING);
    if(!a){LOGE("Asset manifest not found: %s",manifest);return -1;}
    char line[1024];size_t used=0;int copied=0,failed=0;char ch;
    while(AAsset_read(a,&ch,1)>0){
        if(ch=='\n'||used+1>=sizeof(line)){
            line[used]=0;
            while(used>0&&(line[used-1]=='\r'||line[used-1]==' '))line[--used]=0;
            if(used){
                char dest[2048];snprintf(dest,sizeof(dest),"%s/%s",root,line);
                if(copy_asset_file(m,line,dest)==0)copied++;
                else {LOGE("Cannot extract asset %s",line);failed++;}
            }
            used=0;
        }else line[used++]=ch;
    }
    if(used){
        line[used]=0;char dest[2048];snprintf(dest,sizeof(dest),"%s/%s",root,line);
        if(copy_asset_file(m,line,dest)==0)copied++;
        else {LOGE("Cannot extract asset %s",line);failed++;}
    }
    AAsset_close(a);
    if(failed||copied==0){LOGE("Nyson asset extraction incomplete: %d copied, %d failed",copied,failed);return -1;}
    if(version[0]){
        FILE*cached=fopen(marker,"w");
        if(cached){fputs(version,cached);fclose(cached);}
    }
    LOGI("Extracted %d Nyson source assets",copied);
    return 0;
}
static void *runner_thread_main(void *opaque){
    Host*h=(Host*)opaque;
    char *argv[]={"nyson","eval","apps/studio/runner.nys",NULL};
    h->runner_status=h->runtime_main(3,argv);
    h->runner_done=1;
    return NULL;
}
static int start_runner(Host*h){
    const char*root=h->app->activity->internalDataPath;
    AAssetManager*m=h->app->activity->assetManager;
    if(copy_asset_manifest(m,"nyson-assets.list",root)){
        LOGE("Nyson asset extraction failed");
        h->runner_error=1;
        safe_copy(h->runner_error_text,sizeof(h->runner_error_text),"ERROR\tASSET_EXTRACTION_FAILED");
        return -1;
    }
    if(chdir(root)!=0){
        LOGE("Cannot enter Nyson app data directory %s: %s",root,strerror(errno));
        h->runner_error=1;
        safe_copy(h->runner_error_text,sizeof(h->runner_error_text),"ERROR_CHDIR_FAILED");
        return -1;
    }
    LOGI("Nyson working directory: %s",root);
    /* Never fork a live Android/JVM process. Run the Stage 0 entry point on
       a dedicated thread and bridge its standard streams through host pipes. */
    void*runtime=dlopen("libnysonruntime.so",RTLD_NOW|RTLD_LOCAL);
    if(!runtime){
        const char*err=dlerror();
        LOGE("Cannot load Nyson runtime library: %s",err?err:"unknown dlopen error");
        h->runner_error=1;
        safe_copy(h->runner_error_text,sizeof(h->runner_error_text),err?err:"dlopen failed");
        return -1;
    }
    dlerror();
    h->runtime_main=(int (*)(int,char**))dlsym(runtime,"main");
    const char*symerr=dlerror();
    if(symerr||!h->runtime_main){
        LOGE("Nyson runtime has no exported main(): %s",symerr?symerr:"symbol missing");
        h->runner_error=1;
        safe_copy(h->runner_error_text,sizeof(h->runner_error_text),symerr?symerr:"main symbol missing");
        return -1;
    }
    int to[2],from[2];
    if(pipe(to)!=0||pipe(from)!=0){
        LOGE("pipe failed: %s",strerror(errno));
        return -1;
    }
    if(dup2(to[0],STDIN_FILENO)<0||dup2(from[1],STDOUT_FILENO)<0||dup2(from[1],STDERR_FILENO)<0){
        LOGE("stdio pipe setup failed: %s",strerror(errno));
        close(to[0]);close(to[1]);close(from[0]);close(from[1]);
        return -1;
    }
    close(to[0]);close(from[1]);
    setvbuf(stdout,NULL,_IONBF,0);
    setvbuf(stderr,NULL,_IONBF,0);
    h->input_fd=to[1];
    h->output_fd=from[0];
    if(pthread_create(&h->runner_thread,NULL,runner_thread_main,h)!=0){
        LOGE("Cannot create Nyson runtime thread");
        close(h->input_fd);close(h->output_fd);
        h->input_fd=h->output_fd=-1;
        return -1;
    }
    h->runner_thread_started=1;
    fcntl(h->output_fd,F_SETFL,O_NONBLOCK);
    LOGI("Nyson runtime library loaded; runner thread started");
    return 0;
}
static void json_decode(const char*src,char*out,size_t cap){size_t j=0;const char*p=src;if(*p=='"')p++;while(*p&&*p!='"'&&j+1<cap){if(*p=='\\'&&p[1]){p++;switch(*p){case 'n':out[j++]='\n';break;case 'r':out[j++]='\r';break;case 't':out[j++]='\t';break;default:out[j++]=*p;break;}p++;}else out[j++]=*p++;}out[j]=0;}
static void protocol(Host*h,char*line){
 if(!strcmp(line,"FRAME_BEGIN")){h->draw_count=0;return;}
 if(!strncmp(line,"DRAW_RECT\t",10)){if(h->draw_count<512){DrawCommand*c=&h->draw_commands[h->draw_count++];memset(c,0,sizeof(*c));c->kind=1;sscanf(line+10,"%d\t%d\t%d\t%d\t%31s",&c->x,&c->y,&c->w,&c->h,c->color);}return;}
 if(!strncmp(line,"DRAW_TEXT\t",10)){if(h->draw_count<512){DrawCommand*c=&h->draw_commands[h->draw_count++];char raw[512]={0};memset(c,0,sizeof(*c));c->kind=2;if(sscanf(line+10,"%d\t%d\t%d\t%7[^\t]\t%31[^\t]\t%511[^\n]",&c->x,&c->y,&c->scale,c->font,c->color,raw)==6)json_decode(raw,c->text,sizeof(c->text));else{safe_copy(c->font,sizeof(c->font),"sans");safe_copy(c->color,sizeof(c->color),"#EAF3FC");}}return;}
 if(!strcmp(line,"FRAME_END"))return;
 if(!strncmp(line,"FOCUS\t",6)){h->focused=!strcmp(line+6,"source-editor");if(h->focused)ANativeActivity_showSoftInput(h->app->activity,ANATIVEACTIVITY_SHOW_SOFT_INPUT_IMPLICIT);return;}
 if(!strncmp(line,"PICK_DIRECTORY\t",15)||!strncmp(line,"FS_LIST\t",8)||!strncmp(line,"FS_READ\t",8)||!strncmp(line,"FS_WRITE\t",9)||!strncmp(line,"FS_CREATE\t",10)||!strncmp(line,"CLIPBOARD_READ\t",15)||!strncmp(line,"CLIPBOARD_WRITE\t",16)){handle_fs_command(h,line);return;}
 if(!strcmp(line,"READY")){h->ready_received=1;LOGI("Nyson runtime READY");send_viewport(h);return;}
 if(!strncmp(line,"BOOTSTRAP\t",10))LOGI("Nyson child: %s",line+10);
 if(!strncmp(line,"EFFECT\t",7))LOGI("Nyson effect: %s",line+7);
 if(!strncmp(line,"ERROR",5)){LOGE("Nyson runtime: %s",line);h->runner_error=1;safe_copy(h->runner_error_text,sizeof(h->runner_error_text),line);}
}
static void read_runner(Host*h){if(h->output_fd<0)return;char b[4096];ssize_t n;while((n=read(h->output_fd,b,sizeof(b)))>0)for(ssize_t i=0;i<n;i++){if(b[i]=='\n'){h->line[h->line_len]=0;protocol(h,h->line);h->line_len=0;}else if(h->line_len+1<sizeof(h->line))h->line[h->line_len++]=b[i];else h->line_len=0;}}
static void send_event(Host*h,const char*event,const char*json){if(h->input_fd<0)return;char b[HOST_IO_CAP+256];int n=snprintf(b,sizeof(b),"EVENT\t%s\t%s\n",event,json?json:"{}");if(n>0&&(size_t)n<sizeof(b))write(h->input_fd,b,(size_t)n);}
static JNIEnv* bridge_env(Host*h,int*attached){JNIEnv*env=NULL;*attached=0;jint rc=(*h->app->activity->vm)->GetEnv(h->app->activity->vm,(void**)&env,JNI_VERSION_1_6);if(rc==JNI_EDETACHED){if((*h->app->activity->vm)->AttachCurrentThread(h->app->activity->vm,&env,NULL)!=JNI_OK)return NULL;*attached=1;}else if(rc!=JNI_OK)return NULL;return env;}
static int key_unicode(Host*h,AInputEvent*event){int attached=0;JNIEnv*env=bridge_env(h,&attached);if(!env)return 0;jclass cls=(*env)->FindClass(env,"android/view/KeyCharacterMap");jmethodID load=(*env)->GetStaticMethodID(env,cls,"load","(I)Landroid/view/KeyCharacterMap;");jobject map=(*env)->CallStaticObjectMethod(env,cls,load,AInputEvent_getDeviceId(event));jmethodID get=(*env)->GetMethodID(env,cls,"get","(II)I");jint value=map?(*env)->CallIntMethod(env,map,get,AKeyEvent_getKeyCode(event),AKeyEvent_getMetaState(event)):0;if((*env)->ExceptionCheck(env)){(*env)->ExceptionClear(env);value=0;}if(map)(*env)->DeleteLocalRef(env,map);if(attached)(*h->app->activity->vm)->DetachCurrentThread(h->app->activity->vm);return value;}
static jclass bridge_class(JNIEnv*env,jobject activity){jclass activityClass=(*env)->GetObjectClass(env,activity);jclass classClass=(*env)->FindClass(env,"java/lang/Class");jmethodID getLoader=(*env)->GetMethodID(env,classClass,"getClassLoader","()Ljava/lang/ClassLoader;");jobject loader=(*env)->CallObjectMethod(env,activityClass,getLoader);jclass loaderClass=(*env)->FindClass(env,"java/lang/ClassLoader");jmethodID load=(*env)->GetMethodID(env,loaderClass,"loadClass","(Ljava/lang/String;)Ljava/lang/Class;");jstring name=(*env)->NewStringUTF(env,"org.nyson.studio.NysonSafBridgeActivity");jobject result=(*env)->CallObjectMethod(env,loader,load,name);(*env)->DeleteLocalRef(env,name);return (jclass)result;}
static void json_escape(const char*src,char*out,size_t cap){size_t j=0;for(size_t i=0;src[i]&&j+3<cap;i++){char c=src[i];if(c=='"'||c=='\\'){out[j++]='\\';out[j++]=c;}else if(c=='\n'){out[j++]='\\';out[j++]='n';}else if(c=='\r'){out[j++]='\\';out[j++]='r';}else if(c=='\t'){out[j++]='\\';out[j++]='t';}else out[j++]=c;}out[j]=0;}
static void handle_fs_command(Host*h,char*line){int attached=0;JNIEnv*env=bridge_env(h,&attached);if(!env){LOGE("Cannot attach JNI for SAF bridge");return;}jclass cls=bridge_class(env,h->app->activity->clazz);if((*env)->ExceptionCheck(env)){(*env)->ExceptionDescribe(env);(*env)->ExceptionClear(env);}if(!cls){LOGE("SAF bridge class not found");goto done;}
  if(!strncmp(line,"CLIPBOARD_WRITE\t",16)){
    char decoded[HOST_IO_CAP];
    json_decode(line+16,decoded,sizeof(decoded));
    jstring value=(*env)->NewStringUTF(env,decoded);
    jmethodID method=(*env)->GetStaticMethodID(env,cls,"writeClipboard","(Landroid/app/Activity;Ljava/lang/String;)V");
    if(method) (*env)->CallStaticVoidMethod(env,cls,method,h->app->activity->clazz,value);
    if(value) (*env)->DeleteLocalRef(env,value);
    if((*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
    goto done;
  }
  if(!strncmp(line,"CLIPBOARD_READ\t",15)){
    const char *callback=line+15;
    jmethodID method=(*env)->GetStaticMethodID(env,cls,"readClipboard","(Landroid/app/Activity;)Ljava/lang/String;");
    jobject result=method?(*env)->CallStaticObjectMethod(env,cls,method,h->app->activity->clazz):NULL;
    if(result){
      const char *value=(*env)->GetStringUTFChars(env,(jstring)result,NULL);
      char escaped[HOST_IO_CAP],payload[HOST_IO_CAP+64];
      json_escape(value?value:"",escaped,sizeof(escaped));
      snprintf(payload,sizeof(payload),"{\"contents\":\"%s\"}",escaped);
      send_event(h,callback,payload);
      if(value) (*env)->ReleaseStringUTFChars(env,(jstring)result,value);
      (*env)->DeleteLocalRef(env,result);
    }
    if((*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
    goto done;
  }
  if(!strncmp(line,"FS_CREATE\t",10)){char*parent=line+10;char*second=strchr(parent,'\t');if(!second)goto done;*second=0;char*name=second+1;char*third=strchr(name,'\t');if(!third)goto done;*third=0;char*callback=third+1;jstring jparent=(*env)->NewStringUTF(env,parent);jstring jname=(*env)->NewStringUTF(env,name);jmethodID method=(*env)->GetStaticMethodID(env,cls,"createFile","(Landroid/app/Activity;Ljava/lang/String;Ljava/lang/String;)Ljava/lang/String;");jobject result=method?(*env)->CallStaticObjectMethod(env,cls,method,h->app->activity->clazz,jparent,jname):NULL;if(result){const char*json=(*env)->GetStringUTFChars(env,(jstring)result,NULL);if(json){send_event(h,callback,json);(*env)->ReleaseStringUTFChars(env,(jstring)result,json);}(*env)->DeleteLocalRef(env,result);}(*env)->DeleteLocalRef(env,jparent);(*env)->DeleteLocalRef(env,jname);if((*env)->ExceptionCheck(env))(*env)->ExceptionClear(env);goto done;}
if(!strncmp(line,"PICK_DIRECTORY\t",15)){const char*callback=line+15;jmethodID m=(*env)->GetStaticMethodID(env,cls,"launchPicker","(Landroid/app/Activity;Ljava/lang/String;)V");jstring cb=(*env)->NewStringUTF(env,callback);if(m)(*env)->CallStaticVoidMethod(env,cls,m,h->app->activity->clazz,cb);(*env)->DeleteLocalRef(env,cb);}
 else {char *first=strchr(line,'\t');if(!first)goto done;char *path=first+1;char *second=strchr(path,'\t');if(!second)goto done;*second=0;char *arg=second+1;char *callback=NULL;char *contents=NULL;if(!strncmp(line,"FS_WRITE\t",9)){char *third=strrchr(arg,'\t');if(!third)goto done;*third=0;contents=arg;callback=third+1;}else callback=arg;
 jstring jpath=(*env)->NewStringUTF(env,path);jobject result=NULL;jmethodID method=NULL;
 if(!strncmp(line,"FS_LIST\t",8))method=(*env)->GetStaticMethodID(env,cls,"listDirectory","(Landroid/app/Activity;Ljava/lang/String;)Ljava/lang/String;");
 else if(!strncmp(line,"FS_READ\t",8))method=(*env)->GetStaticMethodID(env,cls,"readFile","(Landroid/app/Activity;Ljava/lang/String;)Ljava/lang/String;");
 else if(!strncmp(line,"FS_WRITE\t",9)){char decoded[HOST_IO_CAP];json_decode(contents,decoded,sizeof(decoded));jstring jcontents=(*env)->NewStringUTF(env,decoded);method=(*env)->GetStaticMethodID(env,cls,"writeFile","(Landroid/app/Activity;Ljava/lang/String;Ljava/lang/String;)Ljava/lang/String;");if(method)result=(*env)->CallStaticObjectMethod(env,cls,method,h->app->activity->clazz,jpath,jcontents);(*env)->DeleteLocalRef(env,jcontents);}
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

static void egl_destroy(Host*h){if(h->display!=EGL_NO_DISPLAY){eglMakeCurrent(h->display,h->surface,h->surface,h->context);if(h->text_font)glDeleteTextures(1,&h->text_font);if(h->text_mono&&h->text_mono!=h->text_font)glDeleteTextures(1,&h->text_mono);if(h->text_program)glDeleteProgram(h->text_program);if(h->program)glDeleteProgram(h->program);eglMakeCurrent(h->display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);if(h->context!=EGL_NO_CONTEXT)eglDestroyContext(h->display,h->context);if(h->surface!=EGL_NO_SURFACE)eglDestroySurface(h->display,h->surface);eglTerminate(h->display);}h->display=EGL_NO_DISPLAY;h->surface=EGL_NO_SURFACE;h->context=EGL_NO_CONTEXT;h->program=0;h->text_program=0;h->text_font=0;h->text_mono=0;h->fonts_ready=0;}
static int init_text_renderer(Host*h);\nstatic int egl_init(Host*h){const EGLint a[]={EGL_RENDERABLE_TYPE,EGL_OPENGL_ES2_BIT,EGL_SURFACE_TYPE,EGL_WINDOW_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_NONE};const EGLint ca[]={EGL_CONTEXT_CLIENT_VERSION,2,EGL_NONE};EGLint n,fmt;h->display=eglGetDisplay(EGL_DEFAULT_DISPLAY);if(h->display==EGL_NO_DISPLAY||!eglInitialize(h->display,0,0))return -1;if(!eglChooseConfig(h->display,a,&h->config,1,&n)||!n)return -1;eglGetConfigAttrib(h->display,h->config,EGL_NATIVE_VISUAL_ID,&fmt);ANativeWindow_setBuffersGeometry(h->app->window,0,0,fmt);h->surface=eglCreateWindowSurface(h->display,h->config,h->app->window,NULL);h->context=eglCreateContext(h->display,h->config,EGL_NO_CONTEXT,ca);if(h->surface==EGL_NO_SURFACE||h->context==EGL_NO_CONTEXT||!eglMakeCurrent(h->display,h->surface,h->surface,h->context))return -1;eglQuerySurface(h->display,h->surface,EGL_WIDTH,&h->width);eglQuerySurface(h->display,h->surface,EGL_HEIGHT,&h->height);const char*vs="attribute vec2 p;void main(){gl_Position=vec4(p,0.0,1.0);}";const char*fs="precision mediump float;uniform vec4 c;void main(){gl_FragColor=c;}";GLuint v=glCreateShader(GL_VERTEX_SHADER),f=glCreateShader(GL_FRAGMENT_SHADER);glShaderSource(v,1,&vs,NULL);glCompileShader(v);glShaderSource(f,1,&fs,NULL);glCompileShader(f);h->program=glCreateProgram();glAttachShader(h->program,v);glAttachShader(h->program,f);glBindAttribLocation(h->program,0,"p");glLinkProgram(h->program);glDeleteShader(v);glDeleteShader(f);h->color_loc=glGetUniformLocation(h->program,"c");init_text_renderer(h);return 0;}
static void draw_rect(Host*h,int x,int y,int w,int hh,float r,float g,float b){if(w<=0||hh<=0||h->width<=0||h->height<=0)return;float l=2.0f*x/h->width-1.0f,rr=2.0f*(x+w)/h->width-1.0f,t=1.0f-2.0f*y/h->height,bb=1.0f-2.0f*(y+hh)/h->height;GLfloat v[]={l,t,rr,t,l,bb,rr,bb};glUseProgram(h->program);glUniform4f(h->color_loc,r,g,b,1);glEnableVertexAttribArray(0);glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,0,v);glDrawArrays(GL_TRIANGLE_STRIP,0,4);glDisableVertexAttribArray(0);}

static const unsigned char* glyph(char c){static const unsigned char g[26][7]={{14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},{30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},{14,17,16,23,17,17,15},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},{7,2,2,2,18,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},{17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},{30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},{15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},{17,17,17,17,17,10,4},{17,27,21,21,17,17,17},{17,17,10,4,10,17,17},{17,17,10,4,4,4,4},{31,1,2,4,8,16,31}};static const unsigned char q[7]={14,17,1,2,4,0,4};if(c>='a'&&c<='z')c-=32;return c>='A'&&c<='Z'?g[c-'A']:q;}
static void draw_text_bitmap(Host*h,const char*s,int x,int y,int scale){for(int i=0;s&&s[i];i++){if(s[i]==' '){x+=4*scale;continue;}const unsigned char*p=glyph(s[i]);for(int a=0;a<7;a++)for(int b=0;b<5;b++)if(p[a]&(1<<(4-b)))draw_rect(h,x+b*scale,y+a*scale,scale,scale,.82f,.87f,.95f);x+=6*scale;}}
static GLuint make_shader(GLenum type,const char*source){
    GLuint shader=glCreateShader(type);glShaderSource(shader,1,&source,NULL);glCompileShader(shader);
    GLint ok=0;glGetShaderiv(shader,GL_COMPILE_STATUS,&ok);
    if(!ok){char log[512];GLsizei n=0;glGetShaderInfoLog(shader,sizeof(log),&n,log);LOGE("Text shader compile failed: %s",log);glDeleteShader(shader);return 0;}
    return shader;
}
static int bake_font_texture(const char*path,GLuint*texture,stbtt_bakedchar*chars){
    FILE*f=fopen(path,"rb");if(!f)return -1;
    if(fseek(f,0,SEEK_END)!=0){fclose(f);return -1;}
    long length=ftell(f);if(length<=0||length>16*1024*1024){fclose(f);return -1;}
    rewind(f);unsigned char*font=(unsigned char*)malloc((size_t)length);
    unsigned char*bitmap=(unsigned char*)calloc(1024u*512u,1);
    if(!font||!bitmap){free(font);free(bitmap);fclose(f);return -1;}
    size_t read_count=fread(font,1,(size_t)length,f);fclose(f);
    if(read_count!=(size_t)length){free(font);free(bitmap);return -1;}
    int baked=stbtt_BakeFontBitmap(font,0,32.0f,bitmap,1024,512,32,224,chars);
    free(font);
    if(baked<=0){free(bitmap);LOGE("Unable to bake system font: %s",path);return -1;}
    glGenTextures(1,texture);glBindTexture(GL_TEXTURE_2D,*texture);
    glPixelStorei(GL_UNPACK_ALIGNMENT,1);
    glTexImage2D(GL_TEXTURE_2D,0,GL_ALPHA,1024,512,0,GL_ALPHA,GL_UNSIGNED_BYTE,bitmap);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    free(bitmap);return 0;
}
static int init_text_renderer(Host*h){
    const char*vs="attribute vec2 p;attribute vec2 uv;varying vec2 vUv;void main(){gl_Position=vec4(p,0.0,1.0);vUv=uv;}";
    const char*fs="precision mediump float;uniform sampler2D atlas;uniform vec4 color;varying vec2 vUv;void main(){float a=texture2D(atlas,vUv).a;gl_FragColor=vec4(color.rgb,color.a*a);}";
    GLuint v=make_shader(GL_VERTEX_SHADER,vs),f=make_shader(GL_FRAGMENT_SHADER,fs);
    if(!v||!f)return -1;
    h->text_program=glCreateProgram();glAttachShader(h->text_program,v);glAttachShader(h->text_program,f);
    glBindAttribLocation(h->text_program,0,"p");glBindAttribLocation(h->text_program,1,"uv");glLinkProgram(h->text_program);
    glDeleteShader(v);glDeleteShader(f);
    GLint ok=0;glGetProgramiv(h->text_program,GL_LINK_STATUS,&ok);
    if(!ok){LOGE("Text renderer program link failed");return -1;}
    h->text_color_loc=glGetUniformLocation(h->text_program,"color");
    h->text_sampler_loc=glGetUniformLocation(h->text_program,"atlas");
    if(bake_font_texture("/system/fonts/Roboto-Regular.ttf",&h->text_font,h->font_chars)!=0&&
       bake_font_texture("/system/fonts/NotoSans-Regular.ttf",&h->text_font,h->font_chars)!=0&&
       bake_font_texture("/system/fonts/DroidSans.ttf",&h->text_font,h->font_chars)!=0){
        LOGE("No readable Android sans font; using emergency bitmap text");return -1;
    }
    if(bake_font_texture("/system/fonts/RobotoMono-Regular.ttf",&h->text_mono,h->mono_chars)!=0&&
       bake_font_texture("/system/fonts/DroidSansMono.ttf",&h->text_mono,h->mono_chars)!=0){
        h->text_mono=h->text_font;memcpy(h->mono_chars,h->font_chars,sizeof(h->font_chars));
    }
    h->fonts_ready=1;LOGI("Roboto text renderer initialized");return 0;
}
static int utf8_next(const unsigned char**cursor){
    const unsigned char*p=*cursor;if(!*p)return 0;int cp;
    if(*p<0x80){cp=*p;*cursor=p+1;return cp;}
    if((*p&0xE0)==0xC0&&p[1]){cp=((*p&0x1F)<<6)|(p[1]&0x3F);*cursor=p+2;return cp;}
    if((*p&0xF0)==0xE0&&p[1]&&p[2]){cp=((*p&0x0F)<<12)|((p[1]&0x3F)<<6)|(p[2]&0x3F);*cursor=p+3;return cp;}
    if((*p&0xF8)==0xF0&&p[1]&&p[2]&&p[3]){cp=((*p&7)<<18)|((p[1]&0x3F)<<12)|((p[2]&0x3F)<<6)|(p[3]&0x3F);*cursor=p+4;return cp;}
    *cursor=p+1;return '?';
}
static void draw_textured_glyph(Host*h,const stbtt_aligned_quad*q,float scale){
    float x0=q->x0*scale,y0=q->y0*scale,x1=q->x1*scale,y1=q->y1*scale;
    if(x1<=x0||y1<=y0||h->width<=0||h->height<=0)return;
    float left=2.0f*x0/h->width-1.0f,right=2.0f*x1/h->width-1.0f;
    float top=1.0f-2.0f*y0/h->height,bottom=1.0f-2.0f*y1/h->height;
    const GLfloat vertices[]={left,top,q->s0,q->t0,right,top,q->s1,q->t0,left,bottom,q->s0,q->t1,right,bottom,q->s1,q->t1};
    glEnableVertexAttribArray(0);glEnableVertexAttribArray(1);
    glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,4*sizeof(GLfloat),vertices);
    glVertexAttribPointer(1,2,GL_FLOAT,GL_FALSE,4*sizeof(GLfloat),vertices+2);
    glDrawArrays(GL_TRIANGLE_STRIP,0,4);
    glDisableVertexAttribArray(0);glDisableVertexAttribArray(1);
}
static void draw_text(Host*h,const char*s,int x,int y,int size,const char*hex,const char*font){
    if(!s||!*s)return;
    if(!h->fonts_ready){draw_text_bitmap(h,s,x,y,size>=16?2:1);return;}
    int is_mono=font&&strcmp(font,"mono")==0;
    GLuint texture=is_mono?h->text_mono:h->text_font;
    const stbtt_bakedchar*chars=is_mono?h->mono_chars:h->font_chars;
    int safe_size=size<8?8:size>64?64:size;
    float scale=(float)safe_size/32.0f;
    float pen_x=(float)x/scale,pen_y=((float)y+(float)safe_size*0.78f)/scale;
    float line_x=pen_x;
    float cr=.91f,cg=.95f,cb=.99f;
    if(hex&&hex[0]=='#'&&strlen(hex)>=7){unsigned int rgb=(unsigned int)strtoul(hex+1,NULL,16);cr=((rgb>>16)&255)/255.0f;cg=((rgb>>8)&255)/255.0f;cb=(rgb&255)/255.0f;}
    glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(h->text_program);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,texture);
    glUniform1i(h->text_sampler_loc,0);glUniform4f(h->text_color_loc,cr,cg,cb,1.0f);
    const unsigned char*p=(const unsigned char*)s;
    while(*p){
        int cp=utf8_next(&p);
        if(cp=='\n'){pen_x=line_x;pen_y+=32.0f;continue;}
        if(cp=='\t'){pen_x+=32.0f*4.0f;continue;}
        if(cp<32||cp>255)cp='?';
        stbtt_aligned_quad q;
        stbtt_GetBakedQuad((stbtt_bakedchar*)chars,1024,512,cp-32,&pen_x,&pen_y,&q,1);
        draw_textured_glyph(h,&q,scale);
    }
    glDisable(GL_BLEND);
}
static void draw_frame(Host*h){
    if(h->display==EGL_NO_DISPLAY||h->surface==EGL_NO_SURFACE)return;
    glViewport(0,0,h->width,h->height);glClearColor(.027f,.051f,.086f,1);glClear(GL_COLOR_BUFFER_BIT);
    if(h->runner_error){
        draw_text(h,"NYSON STUDIO",32,32,25,"#EAF3FC","sans");
        draw_text(h,"Nao foi possivel iniciar o runtime.",32,76,16,"#FF8290","sans");
    }else if(!h->ready_received){
        draw_rect(h,32,32,4,h->height>64?h->height-64:4,.16f,.73f,.83f);
        draw_text(h,"NYSON",64,64,30,"#43D8E5","sans");
        draw_text(h,"STUDIO",64,104,20,"#D9E7F6","sans");
        draw_text(h,"Preparando seu ambiente de desenvolvimento...",64,156,15,"#8FA8C3","sans");
        draw_rect(h,64,190,h->width>160?96:48,3,.16f,.73f,.83f);
    }else{
        for(int i=0;i<h->draw_count;i++){
            DrawCommand*c=&h->draw_commands[i];
            if(c->kind==1){
                unsigned int rgb=(unsigned int)strtoul(c->color[0]=='#'?c->color+1:c->color,NULL,16);
                draw_rect(h,c->x,c->y,c->w,c->h,((rgb>>16)&255)/255.0f,((rgb>>8)&255)/255.0f,(rgb&255)/255.0f);
            }else if(c->kind==2){
                draw_text(h,c->text,c->x,c->y,c->scale,c->color,c->font);
            }
        }
    }
    eglSwapBuffers(h->display,h->surface);
}
static void on_command(struct android_app*a,int32_t cmd){Host*h=a->userData;switch(cmd){case APP_CMD_INIT_WINDOW:if(a->window&&egl_init(h)==0){LOGI("Native surface %dx%d",h->width,h->height);send_viewport(h);}else LOGE("EGL init failed");break;case APP_CMD_TERM_WINDOW:egl_destroy(h);break;case APP_CMD_WINDOW_RESIZED:if(h->display!=EGL_NO_DISPLAY){eglQuerySurface(h->display,h->surface,EGL_WIDTH,&h->width);eglQuerySurface(h->display,h->surface,EGL_HEIGHT,&h->height);send_viewport(h);}break;default:break;}}
static int on_input(struct android_app*a,AInputEvent*e){Host*h=a->userData;if(AInputEvent_getType(e)==AINPUT_EVENT_TYPE_MOTION){int action=AMotionEvent_getAction(e)&AMOTION_EVENT_ACTION_MASK;const char*event=NULL;if(action==AMOTION_EVENT_ACTION_DOWN)event="PointerPressed";else if(action==AMOTION_EVENT_ACTION_MOVE)event="PointerMoved";else if(action==AMOTION_EVENT_ACTION_UP||action==AMOTION_EVENT_ACTION_CANCEL)event="PointerReleased";if(event){char payload[96];snprintf(payload,sizeof(payload),"{\"x\":%d,\"y\":%d}",(int)AMotionEvent_getX(e,0),(int)AMotionEvent_getY(e,0));send_event(h,event,payload);}return 1;}
 if(AInputEvent_getType(e)==AINPUT_EVENT_TYPE_KEY&&AKeyEvent_getAction(e)==AKEY_EVENT_ACTION_DOWN&&h->focused){
  int k=AKeyEvent_getKeyCode(e),meta=AKeyEvent_getMetaState(e),cp=key_unicode(h,e);
  const char*key="OTHER";char raw[8]={0},escaped[32],payload[256];
  if((meta&AMETA_CTRL_ON)&&k==AKEYCODE_C)key="COPY";
  else if((meta&AMETA_CTRL_ON)&&k==AKEYCODE_X)key="CUT";
  else if((meta&AMETA_CTRL_ON)&&k==AKEYCODE_V)key="PASTE";
  else if((meta&AMETA_CTRL_ON)&&k==AKEYCODE_Z)key="UNDO";
  else if((meta&AMETA_CTRL_ON)&&k==AKEYCODE_Y)key="REDO";
  else if(k==AKEYCODE_DEL)key="BACKSPACE";
  else if(k==AKEYCODE_FORWARD_DEL)key="DELETE";
  else if(k==AKEYCODE_DPAD_LEFT)key="LEFT";
  else if(k==AKEYCODE_DPAD_RIGHT)key="RIGHT";
  else if(k==AKEYCODE_DPAD_UP)key="UP";
  else if(k==AKEYCODE_DPAD_DOWN)key="DOWN";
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
void android_main(struct android_app*a){app_dummy();Host h;memset(&h,0,sizeof(h));h.app=a;g_host=&h;h.display=EGL_NO_DISPLAY;h.surface=EGL_NO_SURFACE;h.context=EGL_NO_CONTEXT;h.input_fd=h.output_fd=-1;a->userData=&h;a->onAppCmd=on_command;a->onInputEvent=on_input;start_runner(&h);while(!a->destroyRequested){int events;struct android_poll_source*source;int timeout=h.output_fd>=0?16:-1;while(ALooper_pollOnce(timeout,NULL,&events,(void**)&source)>=0){if(source)source->process(a,source);if(a->destroyRequested)break;timeout=0;}read_runner(&h);if(h.runner_thread_started&&h.runner_done&&!h.runner_exit_reported){h.runner_exit_reported=1;h.runner_error=1;char status_text[128];snprintf(status_text,sizeof(status_text),"ERROR\tRUNNER_EXITED code=%d",h.runner_status);safe_copy(h.runner_error_text,sizeof(h.runner_error_text),status_text);LOGE("%s",status_text);}draw_frame(&h);}if(h.input_fd>=0){write(h.input_fd,"QUIT\n",5);close(h.input_fd);h.input_fd=-1;}if(h.runner_thread_started){pthread_join(h.runner_thread,NULL);h.runner_thread_started=0;}if(h.output_fd>=0)close(h.output_fd);egl_destroy(&h);}
