#pragma once
#include <vector>
#include <vtkPoints.h>
#include <Windows.h>
using namespace std;

enum PathType { Boundary, XAxis, YAxis, Round, ParamBoundary, ParamRound, ParamXAxis, ParamYAxis };

//路径顶点结构体
struct pathNode
{
    vtkIdType id;
    double corrdinate[3];
    double normal[3];
    double scalar;
    double width = -1;
    double thickness = -1;

    pathNode() {}

    pathNode(vtkIdType i, double* p, double* n, double s = 0)
    {
        id = i;

        corrdinate[0] = p[0];
        corrdinate[1] = p[1];
        corrdinate[2] = p[2];

        normal[0] = n[0];
        normal[1] = n[1];
        normal[2] = n[2];

        scalar = s;
    }

};

typedef vector<vector<pathNode>> Paths;
typedef vector<pathNode> Path;