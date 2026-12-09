"""Offscreen VTK renders of trimesh meshes."""
import vtk, numpy as np
from vtk.util import numpy_support as ns

def _poly(m):
    pts = vtk.vtkPoints(); pts.SetData(ns.numpy_to_vtk(np.ascontiguousarray(m.vertices, dtype=np.float64), deep=True))
    faces = np.hstack([np.full((len(m.faces), 1), 3), m.faces]).astype(np.int64).ravel()
    cells = vtk.vtkCellArray(); cells.SetCells(len(m.faces), ns.numpy_to_vtkIdTypeArray(faces, deep=True))
    pd = vtk.vtkPolyData(); pd.SetPoints(pts); pd.SetPolys(cells)
    nf = vtk.vtkPolyDataNormals(); nf.SetInputData(pd); nf.SetFeatureAngle(35); nf.SplittingOn(); nf.Update()
    return nf.GetOutput()

def render(items, path, view=(1, -1, 0.8), up=(0, 0, 1), size=(1200, 900), zoom=1.0, focal=None, parallel=False,
           edges=False, bg=(1, 1, 1), dist=None):
    """items: list of (trimesh, (r,g,b), opacity)"""
    ren = vtk.vtkRenderer(); ren.SetBackground(*bg)
    rw = vtk.vtkRenderWindow(); rw.SetOffScreenRendering(1); rw.AddRenderer(ren); rw.SetSize(*size)
    rw.SetMultiSamples(8)
    for (m, col, op) in items:
        mp = vtk.vtkPolyDataMapper(); mp.SetInputData(_poly(m))
        a = vtk.vtkActor(); a.SetMapper(mp)
        pr = a.GetProperty(); pr.SetColor(*col); pr.SetOpacity(op)
        pr.SetSpecular(0.15); pr.SetSpecularPower(20); pr.SetDiffuse(0.75); pr.SetAmbient(0.38)
        if edges:
            pr.EdgeVisibilityOn(); pr.SetEdgeColor(0.2, 0.2, 0.2); pr.SetLineWidth(0.5)
        ren.AddActor(a)
    cam = ren.GetActiveCamera()
    ren.ResetCamera()
    v = np.array(view, float); v /= np.linalg.norm(v)
    if focal is None:
        fp = np.array(cam.GetFocalPoint())
        d = np.linalg.norm(np.array(cam.GetPosition()) - fp)
        cam.SetFocalPoint(*fp); cam.SetPosition(*(fp + v * d)); cam.SetViewUp(*up)
        if parallel:
            cam.ParallelProjectionOn()
        ren.ResetCamera(); cam.Zoom(zoom)
    else:
        fp = np.array(focal, float)
        d = dist if dist else 300.0
        cam.SetFocalPoint(*fp); cam.SetPosition(*(fp + v * d)); cam.SetViewUp(*up)
        cam.SetViewAngle(30.0 / zoom)
        ren.ResetCameraClippingRange()
    light = vtk.vtkLight(); light.SetLightTypeToCameraLight(); light.SetPosition(0.4, 1, 1); light.SetIntensity(0.45)
    ren.AddLight(light)
    l2 = vtk.vtkLight(); l2.SetLightTypeToCameraLight(); l2.SetPosition(-1, -0.3, 0.6); l2.SetIntensity(0.25)
    ren.AddLight(l2)
    rw.Render()
    w = vtk.vtkWindowToImageFilter(); w.SetInput(rw); w.Update()
    p = vtk.vtkPNGWriter(); p.SetFileName(path); p.SetInputConnection(w.GetOutputPort()); p.Write()
