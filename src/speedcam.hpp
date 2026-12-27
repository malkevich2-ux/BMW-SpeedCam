#pragma once
#include <cmath>
namespace speedcam {
using std::sin;
using std::cos;
using std::fabs;
using std::ceil;
// BEGIN SHARED
// Coordinates in degrees. Directions clockwise from north, camera direction
// is the monitored direction of travel. -1 means bidirectional.
// Negative return = hidden. Positive = predicted metres to camera.
static int distanceConfigured(double lat, double lon, double course, double kph,
                      double age, bool valid, bool nav,
                      double clat, double clon, double direction,int warning,int tolerance,int lateral) {
    if (!valid || nav || !(age >= 0 && age <= 4 && kph >= 0 && kph <= 350 &&
        course >= 0 && course < 360 && fabs(lat) < 89 && fabs(lon) <= 180 &&
        fabs(clat) < 89 && fabs(clon) <= 180 &&
        (direction == -1 || (direction >= 0 && direction < 360)))) return -1;
    double rad = 0.017453292519943295;
    if (direction != -1 && cos((direction-course)*rad) < cos(tolerance*rad)) return -1;
    double dx = clon-lon;
    if (dx > 180) dx -= 360;
    if (dx < -180) dx += 360;
    double east = dx*111195*cos(lat*rad);
    double north = (clat-lat)*111195;
    double s = sin(course*rad), c = cos(course*rad);
    double side = east*c-north*s;
    double ahead = east*s+north*c-kph*age/3.6;
    if (fabs(side)>lateral || ahead<=0.001 || ahead>warning+0.001) return -1;
    return (int)ceil(ahead-0.001);
}
static int distanceTo(double lat, double lon, double course, double kph,
                      double age, bool valid, bool nav,
                      double clat, double clon, double direction) {
    return distanceConfigured(lat,lon,course,kph,age,valid,nav,clat,clon,direction,500,30,15);
}
static int displayMode(int metres) {
    return metres <= 0 ? 0 : (metres <= 100 ? 1 : 2);
}
// END SHARED
}
