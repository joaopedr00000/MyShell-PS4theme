#!/usr/bin/env python3
"""Extract the two reference tiles from the user's supplied MP4 (requires cv2/Pillow)."""
import cv2, sys
from pathlib import Path
from PIL import Image
c=cv2.VideoCapture(sys.argv[1])
dest=Path(sys.argv[2]);dest.mkdir(parents=True,exist_ok=True)
for name,t,rect in [('store_tile.png',573.5,(246,180,531,463)),('news_tile.png',30,(252,184,526,458))]:
    c.set(cv2.CAP_PROP_POS_MSEC,t*1000)
    ok,f=c.read()
    if not ok: raise RuntimeError(name)
    im=Image.fromarray(cv2.cvtColor(f,cv2.COLOR_BGR2RGB));w,h=im.size
    x,y,x2,y2=rect
    im.crop((round(x*w/1649),round(y*h/928),round(x2*w/1649),round(y2*h/928))).resize((256,256),Image.Resampling.LANCZOS).save(dest/name)
