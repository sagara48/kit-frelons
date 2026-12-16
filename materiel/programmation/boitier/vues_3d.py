"""Vues 3D du boîtier (VTK, sans écran) : MODE=eclate|monte OUT=fichier.png python3 vues_3d.py [écartement]
Les noms des pièces sont ajoutés ensuite sur l image éclatée."""
import sys, importlib.util, os
ARGS = sys.argv[1:]
sys.argv = ["x", "--verifier"]
spec=importlib.util.spec_from_file_location("b",os.path.join(os.path.dirname(os.path.abspath(__file__)), "boitier.py")); b=importlib.util.module_from_spec(spec); spec.loader.exec_module(b)
import cadquery as cq, vtk
x22=b.MESURE["DIO"][0]
carte=b.arrondi(0,46,0,30,b.Z_CARTE,b.Z_DESSUS,1.5)
barrette=b.pave(x22-1.27,x22+1.27,b.MESURE["DIO"][1]-1.27,b.MESURE["3V1"][1]+1.27,b.Z_DESSUS,b.Z_DESSUS+2.5)
for x,y in b.MESURE.values(): barrette=barrette.union(b.pave(x-0.32,x+0.32,y-0.32,y+0.32,b.Z_DESSUS+2.5,b.Z_DESSUS+8.5))
pointes=None
for x,y in b.POINTES.values():
    p=b.cyl(1.5,b.Z_DESSUS,b.Z_DESSUS+1.5,x,y).union(b.cyl(0.9,b.Z_DESSUS+1.5,b.Z_DESSUS+3.5,x,y)); pointes=p if pointes is None else pointes.union(p)
tag=b.pave(24,39.6,4,12,0,0.2).union(b.cyl(4.8,-1.4,0,36.7,8.0))
E = float(ARGS[0]) if ARGS else 16
mode=os.environ.get("MODE","eclate")
if mode=="eclate":
    pieces=[("fond",b.fond(),"#8f9aa6",(0,0,0)),("carte",carte,"#2f6b1a",(0,0,E*0.7)),("barrette",barrette,"#2C2C2C",(0,0,E*0.7)),("pointes",pointes,"#EF9F27",(0,0,E*0.7)),
            ("couvercle",b.couvercle("rev2"),"#e3dccb",(0,0,E*1.6)),("tag",tag,"#185FA5",(0,0,b.Z_DESSUS+b.S_TAG+E*2.4)),("poussoir",b.presse_tag(),"#1D9E75",(0,0,E*3.0)),("etrier",b.etrier(),"#D85A30",(48,0,E*3.6))]
else:
    pieces=[("fond",b.fond(),"#8f9aa6",(0,0,0)),("barrette",barrette,"#2C2C2C",(0,0,0)),("couvercle",b.couvercle("rev2"),"#e3dccb",(0,0,0)),("poussoir",b.presse_tag(),"#1D9E75",(0,0,0)),("etrier",b.etrier(),"#D85A30",(0,0,0))]
ren=vtk.vtkRenderer(); ren.SetBackground(1,1,1)
import matplotlib.colors as mc
for n,s,col,d in pieces:
    f=f"/tmp/p_{n}.stl"; cq.exporters.export(s.translate(d),f,tolerance=0.02,angularTolerance=0.1)
    r=vtk.vtkSTLReader(); r.SetFileName(f)
    nm=vtk.vtkPolyDataNormals(); nm.SetInputConnection(r.GetOutputPort()); nm.SetFeatureAngle(35)
    m=vtk.vtkPolyDataMapper(); m.SetInputConnection(nm.GetOutputPort())
    a=vtk.vtkActor(); a.SetMapper(m); a.GetProperty().SetColor(*mc.to_rgb(col)); a.GetProperty().SetSpecular(0.15); a.GetProperty().SetAmbient(0.25); a.GetProperty().SetDiffuse(0.8)
    ren.AddActor(a)
    e=vtk.vtkFeatureEdges(); e.SetInputConnection(nm.GetOutputPort()); e.BoundaryEdgesOn(); e.FeatureEdgesOn(); e.SetFeatureAngle(35); e.ManifoldEdgesOff(); e.NonManifoldEdgesOff()
    me=vtk.vtkPolyDataMapper(); me.SetInputConnection(e.GetOutputPort()); me.ScalarVisibilityOff()
    ae=vtk.vtkActor(); ae.SetMapper(me); ae.GetProperty().SetColor(0.15,0.15,0.15); ae.GetProperty().SetLineWidth(1.2); ren.AddActor(ae)
cam=ren.GetActiveCamera(); cam.SetFocalPoint(30,15,E*1.5 if mode=="eclate" else 6); cam.SetPosition(-60,-110,140 if mode=="eclate" else 110); cam.SetViewUp(0,0,1)
ren.ResetCamera(); cam.Zoom(1.0 if mode=="eclate" else 1.15)
w=vtk.vtkRenderWindow(); w.SetOffScreenRendering(1); w.AddRenderer(ren); w.SetSize(1400,1400 if mode=="eclate" else 1000); w.SetMultiSamples(8); w.Render()
out=os.environ.get("OUT","/tmp/vtk.png")
wf=vtk.vtkWindowToImageFilter(); wf.SetInput(w); wf.Update(); pw=vtk.vtkPNGWriter(); pw.SetFileName(out); pw.SetInputConnection(wf.GetOutputPort()); pw.Write()
# positions des étiquettes
co=vtk.vtkCoordinate(); co.SetCoordinateSystemToWorld(); H=w.GetSize()[1]
import json; pos={}
for n,s,col,d in pieces:
    bb=s.val().BoundingBox(); co.SetValue(bb.xmax+d[0], bb.ymin+d[1], (bb.zmin+bb.zmax)/2+d[2]); x,y=co.GetComputedDisplayValue(ren); pos[n]=(x,H-y)
print(json.dumps(pos))
