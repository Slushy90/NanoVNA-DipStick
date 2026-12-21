import subprocess, io
from pypdf import PdfReader, PdfWriter
from reportlab.pdfgen import canvas
from reportlab.lib.pagesizes import A4
raw='/home/claude/manual/raw.pdf'; out='/home/claude/manual/DipStick-Lite-Landscape-User-Manual.pdf'
subprocess.run(['google-chrome','--headless=new','--no-sandbox','--disable-gpu','--no-pdf-header-footer','--print-to-pdf='+raw,'file:///home/claude/manual/manual.html'],stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
r=PdfReader(raw); n=len(r.pages); w=PdfWriter()
for i,p in enumerate(r.pages):
    if i>0:
        b=io.BytesIO(); c=canvas.Canvas(b,pagesize=A4); c.setFont('Helvetica',8); c.setFillGray(0.45)
        c.drawRightString(A4[0]-48,28,f'{i+1} / {n}'); c.drawString(48,28,'DipStick Lite Landscape User Manual · v1.4'); c.save()
        b.seek(0); p.merge_page(PdfReader(b).pages[0])
    w.add_page(p)
w.add_metadata({'/Title':'DipStick Lite Landscape User Manual','/Author':'Slushy90'})
w.write(out); print(n,'pages')
