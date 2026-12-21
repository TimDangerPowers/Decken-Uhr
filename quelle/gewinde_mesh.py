"""Gewinde als Dreiecksnetz (numpy) + robuste Booleans mit manifold3d.
OpenCascade verschluckt bei langen Wendeln die Booleans still, deshalb hier per Netz."""
import math
import numpy as np
import trimesh


def wendel(profil, steigung, z0, hoehe, n_pro_umdr=144):
    """Profil [(r, dz), ...] (gegen den Uhrzeigersinn in der r-z-Ebene) um die Z-Achse als Wendel ziehen."""
    prof = np.asarray(profil, float)
    if _flaeche(prof) < 0:
        prof = prof[::-1]
    umdr = hoehe / steigung
    n = max(2, int(math.ceil(umdr * n_pro_umdr)) + 1)
    m = len(prof)
    t = np.linspace(0, umdr, n)
    a = 2 * math.pi * t
    verts = np.zeros((n, m, 3))
    for j, (r, dz) in enumerate(prof):
        verts[:, j, 0] = r * np.cos(a)
        verts[:, j, 1] = r * np.sin(a)
        verts[:, j, 2] = z0 + steigung * t + dz
    V = verts.reshape(-1, 3)
    F = []
    for i in range(n - 1):
        for j in range(m):
            a0 = i * m + j; a1 = i * m + (j + 1) % m
            b0 = (i + 1) * m + j; b1 = (i + 1) * m + (j + 1) % m
            F.append((a0, b0, b1)); F.append((a0, b1, a1))
    # Deckel (Profil konvex -> Faecher); Orientierung passend zu den Seiten waehlen
    for flip_a in (False, True):
        for flip_e in (False, True):
            G = list(F)
            for j in range(1, m - 1):
                c0 = (0, j + 1, j)
                c1 = ((n - 1) * m, (n - 1) * m + j, (n - 1) * m + j + 1)
                G.append(c0[::-1] if flip_a else c0)
                G.append(c1[::-1] if flip_e else c1)
            mesh = trimesh.Trimesh(V, np.array(G), process=True)
            if mesh.is_winding_consistent and mesh.is_watertight:
                if mesh.volume < 0:
                    mesh.invert()
                return mesh
    raise RuntimeError("Wendel nicht geschlossen")
    return mesh


def _flaeche(p):
    x, y = p[:, 0], p[:, 1]
    return 0.5 * np.sum(x * np.roll(y, -1) - np.roll(x, -1) * y)


def vereinigen(a, b):
    return trimesh.boolean.union([a, b], engine="manifold")


def abziehen(a, b):
    return trimesh.boolean.difference([a, b], engine="manifold")


def schnitt(a, b):
    return trimesh.boolean.intersection([a, b], engine="manifold")
