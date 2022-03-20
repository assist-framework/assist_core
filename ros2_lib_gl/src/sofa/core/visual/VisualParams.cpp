#include <sofa/core/visual/VisualParams.h>
#include <vector>
#include <GL/glu.h>
#include <sofa/type/Mat.h>
#include <ostream>
#include <sstream>

namespace sofa {

namespace core {

namespace visual {

static GLUquadricObj* quadric = gluNewQuadric();

void DrawTool::setMaterial(const type::Vec4f &colour) const {
    glColor4f(colour[0],colour[1],colour[2],colour[3]);
    float c[4] = { (float) colour[0], (float) colour[1], (float) colour[2], (float) colour[3]};

    glMaterialfv (GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, c);
    static const float emissive[4] = { 0.0f, 0.0f, 0.0f, 0.0f};
    static const float specular[4] = { 1.0f, 1.0f, 1.0f, 1.0f};
    glMaterialfv (GL_FRONT_AND_BACK, GL_EMISSION, emissive);
    glMaterialfv (GL_FRONT_AND_BACK, GL_SPECULAR, specular);
    glMaterialf  (GL_FRONT_AND_BACK, GL_SHININESS, 20);
    if (colour[3] < 1)
    {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(0);
    }
    else
    {
        glDisable(GL_BLEND);
        glDepthMask(1);
    }
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

void DrawTool::resetMaterial(const type::Vec4f &colour) const {
    if (colour[3] < 1)
    {
        resetMaterial();
    }
}

void DrawTool::resetMaterial() const {
    glDisable(GL_BLEND);
    glDepthMask(1);
}

void DrawTool::drawTriangleStrip(const std::vector<type::Vector3> &points, const std::vector<type::Vector3>  &normal, const type::Vec4f & colour) const {
    setMaterial(colour);
    glBegin(GL_TRIANGLE_STRIP);
    {
        for (unsigned int i=0; i<normal.size(); ++i)
        {
            glNormal3dv(normal[i].data());
            glVertex3dv(points[2*i].data());
            glVertex3dv(points[2*i+1].data());
        }
    } glEnd();
    resetMaterial(colour);
}

void DrawTool::drawSphere( const type::Vector3 &center, float rad) const {
    glPushMatrix();
    const int subd1=32;
    const int subd2=16;

    gluQuadricDrawStyle(quadric, GLU_FILL);
    gluQuadricOrientation(quadric, GLU_OUTSIDE);
    gluQuadricNormals(quadric, GLU_SMOOTH);
    glPushMatrix();
    glTranslated(center.x(),center.y(),center.z());
    gluSphere(quadric,rad,subd1,subd2);
    glPopMatrix();

    glPopMatrix();
}

void DrawTool::drawTriangleFan(const std::vector<type::Vector3> &points, const std::vector<type::Vector3>  &normal, const type::Vec4f & colour) const {
    if (points.size() < 3) return;
    setMaterial(colour);
    glBegin(GL_TRIANGLE_FAN);

    glNormal3dv(normal[0].data());
    glVertex3dv(points[0].data());
    glVertex3dv(points[1].data());
    glVertex3dv(points[2].data());

    for (unsigned int i=3; i<points.size(); ++i)
    {
        glNormal3dv(normal[i].data());
        glVertex3dv(points[i].data());
    }

    glEnd();
    resetMaterial(colour);
}

void DrawTool::drawCone(const type::Vector3& p1, const type::Vector3 &p2, double radius1, double radius2, const type::Vec4f & colour, int subd) const {
    type::Vector3 tmp = p2-p1;
    setMaterial(colour);
    /* create Vectors p and q, co-planar with the cylinder's cross-sectional disk */
    type::Vector3 p=tmp;
    if (fabs(p[0]) + fabs(p[1]) < 0.00001*tmp.norm())
        p[0] += 1.0;
    else
        p[2] += 1.0;
    type::Vector3 q;
    q = p.cross(tmp);
    p = tmp.cross(q);
    /* do the normalization outside the segment loop */
    p.normalize();
    q.normalize();

    int i2;

    /* build the cylinder from rectangular subd */
    std::vector<type::Vector3> points;
    std::vector<type::Vector3> normals;

    std::vector<type::Vector3> pointsCloseCylinder1;
    std::vector<type::Vector3> normalsCloseCylinder1;
    std::vector<type::Vector3> pointsCloseCylinder2;
    std::vector<type::Vector3> normalsCloseCylinder2;

    type::Vector3 dir=p1-p2; dir.normalize();
    pointsCloseCylinder1.push_back(p1);
    normalsCloseCylinder1.push_back(dir);
    pointsCloseCylinder2.push_back(p2);
    normalsCloseCylinder2.push_back(-dir);


    for (i2=0 ; i2<=subd ; i2++)
    {
        /* sweep out a circle */
        float theta =  (float)( i2 * 2.0f * M_PI / subd );
        float st = sin(theta);
        float ct = cos(theta);
        /* construct normal */
        tmp = p*ct+q*st;
        /* set the normal for the two subseqent points */
        normals.push_back(tmp);

        /* point on disk 1 */
        type::Vector3 w(p1);
        w += tmp*fabs(radius1);
        points.push_back(w);
        pointsCloseCylinder1.push_back(w);
        normalsCloseCylinder1.push_back(dir);

        /* point on disk 2 */
        w=p2;
        w += tmp*fabs(radius2);
        points.push_back(w);
        pointsCloseCylinder2.push_back(w);
        normalsCloseCylinder2.push_back(-dir);
    }
    pointsCloseCylinder1.push_back(pointsCloseCylinder1[1]);
    normalsCloseCylinder1.push_back(normalsCloseCylinder1[1]);
    pointsCloseCylinder2.push_back(pointsCloseCylinder2[1]);
    normalsCloseCylinder2.push_back(normalsCloseCylinder2[1]);


    drawTriangleStrip(points, normals,colour);
    if (radius1 > 0) drawTriangleFan(pointsCloseCylinder1, normalsCloseCylinder1,colour);
    if (radius2 > 0) drawTriangleFan(pointsCloseCylinder2, normalsCloseCylinder2,colour);

    resetMaterial(colour);
}

void DrawTool::drawCylinder(const type::Vector3& p1, const type::Vector3 &p2, double radius, const type::Vec4f & colour, int subd) const {
    drawCone( p1,p2,radius,radius,colour,subd);
}


void DrawTool::drawArrow(const type::Vector3& p1, const type::Vector3 &p2, double radius, const type::Vec4f & colour, int subd) const {
    type::Vector3 p3 = p1*.2 + p2*.8;
    drawCylinder( p1,p3,radius,colour,subd);
    drawCone( p3,p2,radius*2.5f,0,colour,subd);
}

void DrawTool::drawLine(const type::Vector3 &p1, const type::Vector3 &p2, const type::Vec4f& colour) const {
    setMaterial(colour);
    glBegin(GL_LINES);
    glVertex3dv(p1.data());
    glVertex3dv(p2.data());
    glEnd();
    resetMaterial(colour);
}


void DrawTool::draw3DText(const type::Vector3 &position, float scale, const type::Vec4f &color, const char* text) const {
    glColor4fv(color.data());

//    sofa::helper::gl::GlText::draw(text, p, (double)scale);

    type::Mat<4, 4, GLfloat> modelviewM;

    const unsigned int nb_char_width = 16;
    const unsigned int nb_char_height = 16;
    const float worldHeight = 1.0;
    const float worldWidth = 0.5;

    std::ostringstream oss;
    oss << text;
    std::string str = oss.str();
    std::size_t length = str.size();

    std::vector<type::Vector3> vertices;
    std::vector<type::Vector2> UVs;

    glPushAttrib(GL_TEXTURE_BIT);
    glEnable(GL_TEXTURE_2D);

    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    glEnable(GL_ALPHA_TEST);
    glAlphaFunc(GL_GREATER, 0.0);

    glDisable(GL_LIGHTING);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();

    // Makes text always face the viewer by removing the scene rotation
    // get the current modelview matrix
    glGetFloatv(GL_MODELVIEW_MATRIX, modelviewM.ptr());
    modelviewM.transpose();

    type::Vec3d temp(position[0], position[1], position[2]);
    temp = modelviewM.transform(temp);

    glLoadIdentity();
    glTranslatef((float)temp[0], (float)temp[1], (float)temp[2]);
    glScalef((float)scale, (float)scale, (float)scale);
    glRotatef(180.0, 1, 0, 0);

    for (std::size_t j = 0; j < length; j++)
    {
        type::Vector3 vertex_up_left = type::Vector3(j*worldWidth, worldHeight, 0.0);
        type::Vector3 vertex_up_right = type::Vector3(j*worldWidth + worldWidth, worldHeight, 0.0);
        type::Vector3 vertex_down_right = type::Vector3(j*worldWidth + worldWidth, 0.0, 0.0);
        type::Vector3 vertex_down_left = type::Vector3(j*worldWidth, 0.0, 0.0);

        vertices.push_back(vertex_up_left);
        vertices.push_back(vertex_down_left);
        vertices.push_back(vertex_up_right);

        vertices.push_back(vertex_down_right);
        vertices.push_back(vertex_up_right);
        vertices.push_back(vertex_down_left);

        char character = str[j] - 32;

        float uv_x = (character % nb_char_width) / (float)nb_char_width;
        float uv_y = 1.0f - ((character / nb_char_height) / (float)nb_char_height);

        type::Vector2 uv_up_left = type::Vector2(uv_x, (uv_y - (1.0f / (float)nb_char_height)));
        type::Vector2 uv_up_right = type::Vector2(uv_x + (1.0f / (float)nb_char_width), (uv_y - (1.0f / (float)nb_char_height)));
        type::Vector2 uv_down_right = type::Vector2(uv_x + (1.0f / (float)nb_char_width), uv_y);
        type::Vector2 uv_down_left = type::Vector2(uv_x, uv_y);

        UVs.push_back(uv_up_left);
        UVs.push_back(uv_down_left);
        UVs.push_back(uv_up_right);

        UVs.push_back(uv_down_right);
        UVs.push_back(uv_up_right);
        UVs.push_back(uv_down_left);
    }

    glBegin(GL_TRIANGLES);
    for (std::size_t j = 0; j < vertices.size(); j++)
    {
        glTexCoord2dv(UVs[j].data());
        glVertex3dv(vertices[j].data());
    }
    glEnd();

    glPopMatrix();

    glDisable(GL_ALPHA_TEST);
    glPopAttrib();


    glEnable(GL_LIGHTING);
}

}

}

}

