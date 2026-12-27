import java.io.*;
import java.net.*;
import java.nio.charset.StandardCharsets;
import java.util.*;
import java.util.concurrent.*;
import java.awt.EventQueue;
import java.awt.image.BufferedImage;
import javax.imageio.ImageIO;
import java.lang.instrument.*;
import java.security.ProtectionDomain;
import org.objectweb.asm.*;
import com.music.bitchord.desktop.*;
import com.music.bitchord.data.model.Song;
import com.sun.jna.platform.win32.*;
import com.sun.jna.ptr.IntByReference;
import com.grack.nanojson.JsonWriter;

public final class JunkiQueue {
    static volatile Object[] bound;
    static final String prefix="com/music/bitchord/desktop/DesktopAppKt$BitChordDesktopApp$";
    public static void premain(String args, Instrumentation inst){
        // Use a stable SMTC identity when launched from a packaged parent.
        try { Shell32.INSTANCE.SetCurrentProcessExplicitAppUserModelID(new com.sun.jna.WString("BitChord.exe")); }
        catch(LinkageError|RuntimeException ignored){}
        try {
            inst.addTransformer(new ClassFileTransformer(){
                public byte[] transform(ClassLoader loader,String name,Class<?> old,ProtectionDomain pd,byte[] bytes){
                    if(!(prefix+"10$4").equals(name)&&!(prefix+"42$3").equals(name)&&!(prefix+"61$1$6$3$3").equals(name))return null;
                    ClassReader cr=new ClassReader(bytes);
                    ClassWriter cw=new ClassWriter(cr,ClassWriter.COMPUTE_MAXS);
                    cr.accept(new ClassVisitor(Opcodes.ASM9,cw){
                        public MethodVisitor visitMethod(int a,String n,String d,String sig,String[] ex){
                            MethodVisitor mv=super.visitMethod(a,n,d,sig,ex);
                            if(!n.equals("<init>")||Type.getArgumentTypes(d).length!=7)return mv;
                            return new MethodVisitor(Opcodes.ASM9,mv){
                                public void visitInsn(int op){
                                    if(op==Opcodes.RETURN){
                                        int[] order=name.endsWith("$6$3$3")?new int[]{1,2,3,4,5,6,7}:new int[]{3,4,1,2,5,6,7};
                                        for(int i:order)super.visitVarInsn(Opcodes.ALOAD,i);
                                        super.visitMethodInsn(Opcodes.INVOKESTATIC,"JunkiQueue","bind","("+"Ljava/lang/Object;".repeat(7)+")V",false);
                                    }
                                    super.visitInsn(op);
                                }
                            };
                        }
                    },0);
                    return cw.toByteArray();
                }
            });
        } catch(Throwable ignored){}
    }
    public static synchronized void bind(Object queue,Object persistence,Object engine,Object party,Object scope,Object song,Object history){
        boolean start=bound==null;
        bound=new Object[]{queue,persistence,engine,party,scope,song,history};
        if(start)Thread.ofPlatform().daemon().name("JunkiNotch queue").start(JunkiQueue::serve);
    }
    static DesktopQueue current(Object[] a){
        return (DesktopQueue)((androidx.compose.runtime.MutableState<?>)a[0]).getValue();
    }
    static String text(String s){return s==null?"":s;}
    static final Map<String,String> art=Collections.synchronizedMap(new LinkedHashMap<>(32,.75f,true){
        protected boolean removeEldestEntry(Map.Entry<String,String> e){return size()>64;}
    });
    static final Set<String> pending=ConcurrentHashMap.newKeySet();
    static final ExecutorService images=Executors.newFixedThreadPool(2,Thread.ofPlatform().daemon().factory());
    static final Map<String,Long> retry=Collections.synchronizedMap(new LinkedHashMap<>(){
        protected boolean removeEldestEntry(Map.Entry<String,Long> e){return size()>96;}
    });
    static final Map<String,java.util.concurrent.atomic.LongAdder> results=new ConcurrentHashMap<>();
    static void status(String key){results.computeIfAbsent(key,k->new java.util.concurrent.atomic.LongAdder()).increment();}
    static long lastReport=0;
    static void report(){
        if(System.nanoTime()-lastReport<1000000000L)return;
        lastReport=System.nanoTime();
        try{java.nio.file.Files.writeString(java.nio.file.Path.of(System.getProperty("java.io.tmpdir"),"JunkiQueue308-counts.txt"),
            "cached="+art.size()+" pending="+pending.size()+" "+results);}catch(Exception ignored){}
    }
    static BufferedImage decode(byte[] data)throws Exception{
        try(var is=new javax.imageio.stream.MemoryCacheImageInputStream(new ByteArrayInputStream(data))){
            var readers=ImageIO.getImageReaders(is);
            if(readers.hasNext()){
                var r=readers.next();
                try{r.setInput(is);if(r.getWidth(0)>4096||r.getHeight(0)>4096)return null;return r.read(0);}
                finally{r.dispose();}
            }
        }
        if(data.length<16||data[0]!=82||data[1]!=73||data[2]!=70||data[3]!=70||
           data[8]!=87||data[9]!=69||data[10]!=66||data[11]!=80)return null;
        try(var image=org.jetbrains.skia.Image.Companion.makeFromEncoded(data)){
            if(image.getWidth()>4096||image.getHeight()>4096)return null;
            try(var png=image.encodeToData(org.jetbrains.skia.EncodedImageFormat.PNG,100)){
                if(png==null)return null;
                status("webp");
                try(var stream=new javax.imageio.stream.MemoryCacheImageInputStream(new ByteArrayInputStream(png.getBytes()))){
                    return ImageIO.read(stream);
                }
            }
        }
    }
    // Only resolve the thumbnail supplied by BitChord. No synthesized URLs.
    static URI thumbnail(String input){
        String text=input.trim();
        if(text.startsWith("//"))text="https:"+text;
        URI u=URI.create(text);
        if(u.getHost()==null||u.getRawUserInfo()!=null||u.getPort()!=-1&&u.getPort()!=443)return null;
        String host=u.getHost().toLowerCase(Locale.ROOT);
        boolean allowed=Set.of("i.ytimg.com","img.youtube.com","yt3.googleusercontent.com","yt3.ggpht.com",
            "i.scdn.co","image-cdn-ak.spotifycdn.com","image-cdn-fa.spotifycdn.com","images.genius.com").contains(host)
            ||host.matches("i[1-4][.]ytimg[.]com|lh[1-6][.](googleusercontent|ggpht)[.]com|is[1-5]-ssl[.]mzstatic[.]com");
        if(!allowed)return null;
        if("http".equalsIgnoreCase(u.getScheme()))return URI.create("https:"+u.getRawSchemeSpecificPart());
        return "https".equalsIgnoreCase(u.getScheme())?u:null;
    }
    static byte[] fetchImage(URI uri)throws IOException{
        for(int i=0;i<3&&uri!=null;i++){
            var con=(HttpURLConnection)uri.toURL().openConnection();
            try{
                con.setConnectTimeout(2500);con.setReadTimeout(3000);con.setInstanceFollowRedirects(false);
                con.setRequestProperty("Accept","image/jpeg, image/png, image/webp");
                int code=con.getResponseCode();
                if(code==301||code==302||code==307||code==308){
                    String next=con.getHeaderField("Location");
                    if(next==null)return null;
                    uri=thumbnail(uri.resolve(next).toString());
                    continue;
                }
                if(code!=200){status("http"+code);return null;}
                try(InputStream in=con.getInputStream()){return in.readNBytes(2097153);}
            }finally{con.disconnect();}
        }
        status("blocked");return null;
    }
    static String cover(Song s){
        String url=text(s.getThumbnailUrl());
        if(url.isBlank()){status("empty");return "";}
        String old=art.get(url);
        if(old!=null)return old;
        if(retry.getOrDefault(url,0L)>System.currentTimeMillis())return "";
        if(pending.size()<10&&pending.add(url))images.submit(()->{
            try {
                URI uri=thumbnail(url);
                if(uri==null){
                    status("blocked");
                    retry.put(url,System.currentTimeMillis()+300000);
                    return;
                }
                byte[] data=fetchImage(uri);
                if(data==null)return;
                if(data.length>2097152){status("large");return;}
                var bmp=decode(data);
                if(bmp==null){status("format");return;}
                int w=bmp.getWidth(),h=bmp.getHeight(),side=Math.min(w,h);
                BufferedImage small=new BufferedImage(64,64,BufferedImage.TYPE_INT_RGB);
                        var g=small.createGraphics();
                        g.setRenderingHint(java.awt.RenderingHints.KEY_INTERPOLATION,java.awt.RenderingHints.VALUE_INTERPOLATION_BILINEAR);
                        g.drawImage(bmp,0,0,64,64,(w-side)/2,(h-side)/2,(w+side)/2,(h+side)/2,null);g.dispose();
                        var out=new ByteArrayOutputStream();
                        try(var os=new javax.imageio.stream.MemoryCacheImageOutputStream(out)){ImageIO.write(small,"png",os);}
                        art.put(url,Base64.getEncoder().encodeToString(out.toByteArray()));
                status("ok");
            }catch(Exception|LinkageError error){status(error.getClass().getSimpleName());}
            finally{
                if(!art.containsKey(url))retry.merge(url,System.currentTimeMillis()+20000,Math::max);else retry.remove(url);
                pending.remove(url);
            }
        });
        return "";
    }
    static DesktopQueue observed;
    static long epoch=System.nanoTime()&0x1fffffffffffL;
    static String handle(String request)throws Exception{
        Object[] a=bound;
        DesktopQueue q=current(a);
        if(q==null||q.getCurrent()==null)return "{}";
        if(q!=observed){observed=q;epoch++;}
        String[] parts=request.split(" ");
        var songs=q.getSongs();int pos=q.getIndex();
        if(parts.length==4&&parts[0].equals("jump")){
            int n=Integer.parseInt(parts[2]);
            if(Long.parseLong(parts[1])!=epoch||n<=pos||n>=songs.size()||n>pos+50||!parts[3].equals(songs.get(n).getVideoId()))return "{}";
            EventQueue.invokeLater(()->{
                try{
                    if(bound[0]!=a[0]||current(a)!=q||!parts[3].equals(q.getSongs().get(n).getVideoId()))return;
                    for(var m:DesktopAppKt.class.getMethods())if(m.getName().equals("access$BitChordDesktopApp$playQueueIndex")&&m.getParameterCount()==8){
                        m.invoke(null,a[0],a[1],a[2],a[3],a[4],a[5],a[6],n);break;
                    }
                }catch(Exception ignored){}
            });
        }else if(parts.length!=2||!parts[0].equals("get"))return "{}";
        int offset=parts.length==2?Math.max(0,Math.min(49,Integer.parseInt(parts[1]))):0;
        var list=new ArrayList<Map<String,Object>>();
        for(int i=pos+1;i<songs.size()&&i<=pos+50;i++){
            Song s=songs.get(i);
            list.add(Map.of("index",i,"id",text(s.getVideoId()),"title",text(s.getTitle()),"artist",text(s.getArtist()),
                "cover",i>pos+offset&&i<=pos+offset+4?cover(s):""));
        }
        report();
        return JsonWriter.string(Map.of("title",text(q.getCurrent().getTitle()),"artist",text(q.getCurrent().getArtist()),"up_next",list,"epoch",epoch));
    }
    static void serve(){
        Kernel32 k=Kernel32.INSTANCE;
        String path="\\\\.\\pipe\\JunkiNotch.BitChord.300."+ProcessHandle.current().pid();
        while(true){
            var pipe=k.CreateNamedPipe(path,3,14,1,262144,256,500,null);
            if(WinBase.INVALID_HANDLE_VALUE.equals(pipe))return;
            try{
                if(!k.ConnectNamedPipe(pipe,null)&&k.GetLastError()!=535)continue;
                var pid=new WinDef.ULONGByReference();
                if(!k.GetNamedPipeClientProcessId(pipe,pid))continue;
                var exe=ProcessHandle.of(pid.getValue().longValue()).flatMap(p->p.info().command()).orElse("");
                if(!exe.equalsIgnoreCase(System.getenv("SystemRoot")+"\\explorer.exe"))continue;
                byte[] buf=new byte[160];var count=new IntByReference();
                if(!k.ReadFile(pipe,buf,buf.length,count,null))continue;
                String cmd=new String(buf,0,count.getValue(),StandardCharsets.US_ASCII);
                byte[] out=handle(cmd).getBytes(StandardCharsets.UTF_8);
                if(out.length<=262144&&k.WriteFile(pipe,out,out.length,count,null))k.FlushFileBuffers(pipe);
            }catch(Exception ignored){}finally{k.DisconnectNamedPipe(pipe);k.CloseHandle(pipe);}
        }
    }
}
