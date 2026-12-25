#pragma once
#include <QtCore/qglobal.h>

#if defined(CADMODEL_LIB)
#define CADMODEL_LIB_EXPORT Q_DECL_EXPORT
#else
#define CADMODEL_LIB_EXPORT
#endif
