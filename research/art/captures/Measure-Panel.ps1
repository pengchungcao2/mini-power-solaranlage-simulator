# Inputs are the fixed 1920x1080 UI captures, plus the optional offline
# 1440x810 tag-s6.jpg reference. No file writes or image transformations.
# All patch bounds are native pixels [x0,x1) x [y0,y1), origin top left.
param([Parameter(Mandatory=$true)][string[]]$Files)
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
if (-not ('SolarPanelQA.Probe' -as [type])) {
Add-Type -TypeDefinition @'
using System;
using System.Collections.Generic;
namespace SolarPanelQA {
 public class Sample {
    public string Column, Material;
    public int N,White255,Any255,NearWhite250;
    public double P05,P50,P95,MeanY,MeanS;
 }
 public class UI {
    public string Label,Background,Text;
    public double Contrast;
    public int N,BackgroundN,TextN;
 }
 public class Probe {
    readonly byte[] pixels;
    readonly int w;
    public Probe(byte[] buf,int width) {pixels=buf;w=width;}
    static int Percentile(int[] hist,int n,int p) {
       int sum=0;
       for(int i=0;i<hist.Length;i++) {sum+=hist[i]; if(sum*100L>=p*n) return i;}
       throw new InvalidOperationException("Empty region");
    }
    // Measure disjoint interior material rectangles. No colour-threshold
    // segmentation, so clipped white pixels cannot fall outside the mask.
    public Sample Material(string column,string name,int offset,int[] boxes) {
       Sample row=new Sample{Column=column,Material=name};
       var hist=new int[25501];
       for(int f=0;f<boxes.Length;f+=4)
       for(int y=boxes[f+1];y<boxes[f+3];y++)
       for(int x=boxes[f]+offset;x<boxes[f+2]+offset;x++) {
           int i=(y*w+x)*4,b=pixels[i],g=pixels[i+1],r=pixels[i+2];
           int hi=Math.Max(r,Math.Max(g,b)),lo=Math.Min(r,Math.Min(g,b));
           int l=2126*r+7152*g+722*b;
           hist[(l+50)/100]++;
           row.N++;
           row.MeanY+=l/10000.0;
           if(hi>0)row.MeanS+=255.0*(hi-lo)/hi;
           if(lo==255)row.White255++;
           if(hi==255)row.Any255++;
           if(lo>=250)row.NearWhite250++;
       }
       row.MeanY=Math.Round(row.MeanY/row.N,3);
       row.MeanS=Math.Round(row.MeanS/row.N,3);
       row.P05=Percentile(hist,row.N,5)/100.0;
       row.P50=Percentile(hist,row.N,50)/100.0;
       row.P95=Percentile(hist,row.N,95)/100.0;
       return row;
    }
    static double Linear(int a) {
        double c=(a&255)/255.0;
        return c<=0.04045?c/12.92:Math.Pow((c+0.055)/1.055,2.4);
    }
    static double Luminance(int rgb) {
        return .2126*Linear(rgb>>16)+.7152*Linear(rgb>>8)+.0722*Linear(rgb);
    }
    // These are single-label, flat-fill interiors. Background is the modal
    // pixel. Estimate solid glyph ink from the most contrasting RGB value
    // repeated >=4 times, not from an isolated fringe pixel.
    public UI Label(string name,int x0,int y0,int x1,int y1) {
       var counts=new Dictionary<int,int>();
       int bg=0,bgCount=0;
       for(int y=y0;y<y1;y++)for(int x=x0;x<x1;x++) {
          int i=(y*w+x)*4,rgb=(pixels[i+2]<<16)|(pixels[i+1]<<8)|pixels[i],n;
          counts.TryGetValue(rgb,out n); counts[rgb]=++n;
          if(n>bgCount){bgCount=n;bg=rgb;}
       }
       double bgY=Luminance(bg)+.05,peak=1;
       int fg=bg,fgCount=0;
       foreach(var pair in counts) {
          if(pair.Value<4 || pair.Key==bg) continue;
          double y=Luminance(pair.Key)+.05,ratio=Math.Max(y,bgY)/Math.Min(y,bgY);
          if(ratio>peak) {peak=ratio;fg=pair.Key;fgCount=pair.Value;}
       }
       return new UI{Label=name,N=(x1-x0)*(y1-y0),Background="#"+bg.ToString("X6"),
           Text="#"+fg.ToString("X6"),BackgroundN=bgCount,TextN=fgCount,Contrast=Math.Round(peak,3)};
    }
 }
}
'@
}
foreach ($file in $Files) {
    $item=Get-Item -LiteralPath $file
    $reference=$item.BaseName -eq 'tag-s6'
    if (!$reference -and $item.BaseName -notmatch '^(06-comparison|08-phone)$') {throw "Unknown layout: $file"}
    $img=[System.Drawing.Bitmap]::new($item.FullName)
    try {
        $w=$img.Width
        $h=$img.Height
        if (($reference -and ($w -ne 1440 -or $h -ne 810)) -or
            (!$reference -and ($w -ne 1920 -or $h -ne 1080))) {throw "Unexpected dimensions: $file"}
        $rect=[Drawing.Rectangle]::new(0,0,$w,$h)
        $lock=$img.LockBits($rect,[Drawing.Imaging.ImageLockMode]::ReadOnly,[Drawing.Imaging.PixelFormat]::Format32bppArgb)
        try {
            $pixels=[byte[]]::new($w*$h*4)
            for ($line=0;$line -lt $h;$line++) {
                [Runtime.InteropServices.Marshal]::Copy([IntPtr]::Add($lock.Scan0,$lock.Stride*$line),$pixels,4*$w*$line,4*$w)
            }
        } finally {$img.UnlockBits($lock)}
    } finally {$img.Dispose()}
    $q=[SolarPanelQA.Probe]::new($pixels,$w)
    $regions=@()
    $labels=@()
    if($reference) {
        # Offline geometry differs. Sample bare roof and each of the six modules.
        $regions+=$q.Material('Reference','Tile',0,[int[]]@(430,90,1200,184,1000,204,1310,650,434,387,957,436))
        $regions+=$q.Material('Reference','PV',0,[int[]]@(607,243,663,353,705,235,755,347,886,214,929,326,470,527,540,650,578,523,648,645,804,472,858,599))
    } elseif ($item.BaseName -eq '06-comparison') {
        # SolarLabControls.h view() at 4/3 scale. Three viewport origins
        # (32,272), (656,272), (1280,272). Use four roof strips, omitting
        # the chimney, badges and inverter, and four PV cell interiors.
        $roof=[int[]]@(110,348,518,400,498,400,606,591,79,411,163,535,201,550,456,591)
        $panels=[int[]]@(202,448,253,496,278,448,322,496,351,448,394,496,422,448,452,496)
        foreach($col in 0..2) {
            $dx=624*$col
            $id=@('A','B','C')[$col]
            $regions+=$q.Material($id,'Tile',$dx,$roof)
            $regions+=$q.Material($id,'PV',$dx,$panels)
            $labels+=$q.Label("$id power",58+$dx,558,168+$dx,585)
            $labels+=$q.Label("$id savings",395+$dx,939,558+$dx,993)
            $labels+=$q.Label("$id inverter",44+$dx,626,192+$dx,666)
        }
        $labels+=$q.Label('Anlagentest',100,12,322,55)
        $labels+=$q.Label('Pause',605,94,692,134)
        $labels+=$q.Label('Simulation notice',347,1044,1556,1078)
    } else {
        # SolarFront.h answer(i) = (95,523+55*i,412,47) at 4/3 scale.
        foreach($i in 0..2) {
            $mid=[int][Math]::Round((523+55*$i+23.5)*4/3)
            $labels+=$q.Label("Choice $($i+1)",196,$mid-18,620,$mid+18)
            $labels+=$q.Label("Number $($i+1)",151,$mid-11,173,$mid+11)
        }
        $labels+=$q.Label('Gateway offline',126,628,380,679)
        $labels+=$q.Label('Offline',514,133,646,175)
        $labels+=$q.Label('Solar-App',120,117,302,176)
        $labels+=$q.Label('Minimize',294,941,510,983)
    }
    [pscustomobject]@{File=$item.FullName; Width=$w; Height=$h; Regions=$regions; UI=$labels}
}
