import java.awt.image.BufferedImage;
import java.io.*;
import javax.imageio.ImageIO;
public class QA {
 public static void main(String[] args)throws Exception{
  for(String u:new String[]{"//i3.ytimg.com/a","https://LH5.googleusercontent.com/a","https://i.ytimg.com:443/a","https://is4-ssl.mzstatic.com/a"})
   if(JunkiQueue.thumbnail(u)==null)throw new Exception();
  for(String u:new String[]{"file:///local","https://i.ytimg.com.fake/a","https://127.0.0.1/","https://a@i.ytimg.com/","https://i.ytimg.com:444/"})
   if(JunkiQueue.thumbnail(u)!=null)throw new Exception();
  System.out.println("thumbnail policy OK");
  var bmp=new BufferedImage(64,64,BufferedImage.TYPE_INT_RGB);
  for(String fmt:new String[]{"png","jpg"}){
   var out=new ByteArrayOutputStream();ImageIO.write(bmp,fmt,out);
   if(JunkiQueue.decode(out.toByteArray()).getWidth()!=64)throw new Exception();
   System.out.println(fmt+" OK");
  }
  if(JunkiQueue.decode(new byte[64])!=null)throw new Exception();
  System.out.println("invalid rejected");
 }
}
