# Math and spatial utilities

[Shared utilities](../README.md) · [CircuitAI runtime](../../README.md)

These helpers work with world positions, site groups, and polygons. Most map geometry uses the horizontal X/Z plane. For example, [MetalData](../../resource/MetalData.cpp) groups extraction sites with `CHierarchCluster` and encloses each group with `CEncloseCircle`. [AllyTeam](../../unit/ally/AllyTeam.cpp) uses `CQuadField` to find nearby enemy or inferred contacts and `RayBox` to test for intersections along a line.

## Geometry and spatial queries

| Files | What they do |
| --- | --- |
| [Geometry.h](Geometry.h) | Inline tests for map bounds, distances, and approximate position equality, plus nearby point generation and a point adapter for nanoflann nearest-neighbor searches. |
| [QuadField.h](QuadField.h), [QuadField.cpp](QuadField.cpp) | Index enemy and inferred contacts in a coarse grid (friendly-unit storage methods exist with no production callers). A ray lookup returns cell indices; nearby lookups return candidates (and `Exact` variants also test distance). Keep the field alive until `QuadFieldQuery` is destroyed, use a fresh query per lookup into the same result member, and avoid copying queries. Updated by [EnemyManager](../../unit/enemy/EnemyManager.cpp). |
| [RayBox.h](RayBox.h), [RayBox.cpp](RayBox.cpp) | Test rays against axis-aligned boxes. `AllyTeam` uses `Intersection` (positive-length hit) on fixed-size boxes around candidate contacts; `IntersectFront` (no production callers) accepts single-point contact and can return a hit with a NaN parameter for an in-plane ray. |
| [Region.h](Region.h), [Region.cpp](Region.cpp) | Represent boxes, polygons, and polygon collections, testing point containment and sampling random points by triangle area. [SetupData](../../setup/SetupData.cpp) constructs start regions from engine and game settings. |
| [poly1tri.h](poly1tri.h), [poly1tri.cpp](poly1tri.cpp) | Split a polygon into triangles by ear clipping so `CRegion` can compute areas and sample random points. |
| [EncloseCircle.h](EncloseCircle.h), [EncloseCircle.cpp](EncloseCircle.cpp) | Compute a smallest enclosing circle in the X/Z plane for [MetalData](../../resource/MetalData.cpp) and [DefenceData](../../setup/DefenceData.cpp). |
| [ConvexHull.h](ConvexHull.h), [ConvexHull.cpp](ConvexHull.cpp) | Order points around a pivot for debug drawing (currently has no production callers; hull pruning is disabled, so the outline can pass through interior points). |

## Clustering and numerical helpers

| Files | What they do |
| --- | --- |
| [HierarchCluster.h](HierarchCluster.h), [HierarchCluster.cpp](HierarchCluster.cpp) | Merge the closest groups until separation exceeds the cutoff, using complete-link distance and updating the supplied distance table in place. Used by `MetalData` and `DefenceData`. |
| [RagMatrix.h](RagMatrix.h) | Store entries for unordered pairs in the strict lower triangle (`row > col`) of a matrix. Used by `CHierarchCluster` and [GridAnalyzer](../../map/GridAnalyzer.h). |
| [KMeansCluster.h](KMeansCluster.h), [KMeansCluster.cpp](KMeansCluster.cpp) | Run one k-means step in the X/Z plane, averaging all three coordinates and replacing zero/empty centers with the first input point (no production callers; `CEnemyManager` implements its own inline k-means). |
| [ApproxMNK.h](ApproxMNK.h), [ApproxMNK.cpp](ApproxMNK.cpp) | Fit a polynomial of at most fourth degree by least squares using `CGaussSolver` (no production callers). |
| [GaussSolver.h](GaussSolver.h), [GaussSolver.cpp](GaussSolver.cpp) | Solve nonempty square linear systems up to 200 rows by Gaussian elimination in place (called only by `CApproxMNK`). |
| [LagrangeInterPol.h](LagrangeInterPol.h), [LagrangeInterPol.cpp](LagrangeInterPol.cpp) | Evaluate a Lagrange interpolation polynomial through supplied X/Y samples (no production callers). |
