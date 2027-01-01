import sys; from PIL import Image
l=[Image.open(x) for x in sys.argv[2:]]; A=Image.new('RGB',(len(l)*834,max(x.height for x in l)),'#555')
[A.paste(x,(i*834,0)) for i,x in enumerate(l)]; A.resize((A.width//2,A.height//2)).save(sys.argv[1])
