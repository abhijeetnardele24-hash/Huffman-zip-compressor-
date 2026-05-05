/****************************************************************************
** Meta object code from reading C++ file 'FilePanel.h'
**
** Created by: The Qt Meta Object Compiler version 68 (Qt 6.6.3)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../../../../src/gui/FilePanel.h"
#include <QtCore/qmetatype.h>

#if __has_include(<QtCore/qtmochelpers.h>)
#include <QtCore/qtmochelpers.h>
#else
QT_BEGIN_MOC_NAMESPACE
#endif


#include <memory>

#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'FilePanel.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 68
#error "This file was generated using the moc from 6.6.3. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

#ifndef Q_CONSTINIT
#define Q_CONSTINIT
#endif

QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
QT_WARNING_DISABLE_GCC("-Wuseless-cast")
namespace {

#ifdef QT_MOC_HAS_STRINGDATA
struct qt_meta_stringdata_CLASSFilePanelENDCLASS_t {};
constexpr auto qt_meta_stringdata_CLASSFilePanelENDCLASS = QtMocHelpers::stringData(
    "FilePanel",
    "uploadRequested",
    "",
    "compressRequested",
    "decompressRequested",
    "batchCompressRequested",
    "batchDecompressRequested",
    "saveCompressedRequested",
    "saveOutputRequested",
    "cancelRequested",
    "rerunRequested",
    "filesDropped",
    "filePaths"
);
#else  // !QT_MOC_HAS_STRING_DATA
struct qt_meta_stringdata_CLASSFilePanelENDCLASS_t {
    uint offsetsAndSizes[26];
    char stringdata0[10];
    char stringdata1[16];
    char stringdata2[1];
    char stringdata3[18];
    char stringdata4[20];
    char stringdata5[23];
    char stringdata6[25];
    char stringdata7[24];
    char stringdata8[20];
    char stringdata9[16];
    char stringdata10[15];
    char stringdata11[13];
    char stringdata12[10];
};
#define QT_MOC_LITERAL(ofs, len) \
    uint(sizeof(qt_meta_stringdata_CLASSFilePanelENDCLASS_t::offsetsAndSizes) + ofs), len 
Q_CONSTINIT static const qt_meta_stringdata_CLASSFilePanelENDCLASS_t qt_meta_stringdata_CLASSFilePanelENDCLASS = {
    {
        QT_MOC_LITERAL(0, 9),  // "FilePanel"
        QT_MOC_LITERAL(10, 15),  // "uploadRequested"
        QT_MOC_LITERAL(26, 0),  // ""
        QT_MOC_LITERAL(27, 17),  // "compressRequested"
        QT_MOC_LITERAL(45, 19),  // "decompressRequested"
        QT_MOC_LITERAL(65, 22),  // "batchCompressRequested"
        QT_MOC_LITERAL(88, 24),  // "batchDecompressRequested"
        QT_MOC_LITERAL(113, 23),  // "saveCompressedRequested"
        QT_MOC_LITERAL(137, 19),  // "saveOutputRequested"
        QT_MOC_LITERAL(157, 15),  // "cancelRequested"
        QT_MOC_LITERAL(173, 14),  // "rerunRequested"
        QT_MOC_LITERAL(188, 12),  // "filesDropped"
        QT_MOC_LITERAL(201, 9)   // "filePaths"
    },
    "FilePanel",
    "uploadRequested",
    "",
    "compressRequested",
    "decompressRequested",
    "batchCompressRequested",
    "batchDecompressRequested",
    "saveCompressedRequested",
    "saveOutputRequested",
    "cancelRequested",
    "rerunRequested",
    "filesDropped",
    "filePaths"
};
#undef QT_MOC_LITERAL
#endif // !QT_MOC_HAS_STRING_DATA
} // unnamed namespace

Q_CONSTINIT static const uint qt_meta_data_CLASSFilePanelENDCLASS[] = {

 // content:
      12,       // revision
       0,       // classname
       0,    0, // classinfo
      10,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
      10,       // signalCount

 // signals: name, argc, parameters, tag, flags, initial metatype offsets
       1,    0,   74,    2, 0x06,    1 /* Public */,
       3,    0,   75,    2, 0x06,    2 /* Public */,
       4,    0,   76,    2, 0x06,    3 /* Public */,
       5,    0,   77,    2, 0x06,    4 /* Public */,
       6,    0,   78,    2, 0x06,    5 /* Public */,
       7,    0,   79,    2, 0x06,    6 /* Public */,
       8,    0,   80,    2, 0x06,    7 /* Public */,
       9,    0,   81,    2, 0x06,    8 /* Public */,
      10,    0,   82,    2, 0x06,    9 /* Public */,
      11,    1,   83,    2, 0x06,   10 /* Public */,

 // signals: parameters
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::QStringList,   12,

       0        // eod
};

Q_CONSTINIT const QMetaObject FilePanel::staticMetaObject = { {
    QMetaObject::SuperData::link<QWidget::staticMetaObject>(),
    qt_meta_stringdata_CLASSFilePanelENDCLASS.offsetsAndSizes,
    qt_meta_data_CLASSFilePanelENDCLASS,
    qt_static_metacall,
    nullptr,
    qt_incomplete_metaTypeArray<qt_meta_stringdata_CLASSFilePanelENDCLASS_t,
        // Q_OBJECT / Q_GADGET
        QtPrivate::TypeAndForceComplete<FilePanel, std::true_type>,
        // method 'uploadRequested'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'compressRequested'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'decompressRequested'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'batchCompressRequested'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'batchDecompressRequested'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'saveCompressedRequested'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'saveOutputRequested'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'cancelRequested'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'rerunRequested'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'filesDropped'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QStringList &, std::false_type>
    >,
    nullptr
} };

void FilePanel::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<FilePanel *>(_o);
        (void)_t;
        switch (_id) {
        case 0: _t->uploadRequested(); break;
        case 1: _t->compressRequested(); break;
        case 2: _t->decompressRequested(); break;
        case 3: _t->batchCompressRequested(); break;
        case 4: _t->batchDecompressRequested(); break;
        case 5: _t->saveCompressedRequested(); break;
        case 6: _t->saveOutputRequested(); break;
        case 7: _t->cancelRequested(); break;
        case 8: _t->rerunRequested(); break;
        case 9: _t->filesDropped((*reinterpret_cast< std::add_pointer_t<QStringList>>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (FilePanel::*)();
            if (_t _q_method = &FilePanel::uploadRequested; *reinterpret_cast<_t *>(_a[1]) == _q_method) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (FilePanel::*)();
            if (_t _q_method = &FilePanel::compressRequested; *reinterpret_cast<_t *>(_a[1]) == _q_method) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (FilePanel::*)();
            if (_t _q_method = &FilePanel::decompressRequested; *reinterpret_cast<_t *>(_a[1]) == _q_method) {
                *result = 2;
                return;
            }
        }
        {
            using _t = void (FilePanel::*)();
            if (_t _q_method = &FilePanel::batchCompressRequested; *reinterpret_cast<_t *>(_a[1]) == _q_method) {
                *result = 3;
                return;
            }
        }
        {
            using _t = void (FilePanel::*)();
            if (_t _q_method = &FilePanel::batchDecompressRequested; *reinterpret_cast<_t *>(_a[1]) == _q_method) {
                *result = 4;
                return;
            }
        }
        {
            using _t = void (FilePanel::*)();
            if (_t _q_method = &FilePanel::saveCompressedRequested; *reinterpret_cast<_t *>(_a[1]) == _q_method) {
                *result = 5;
                return;
            }
        }
        {
            using _t = void (FilePanel::*)();
            if (_t _q_method = &FilePanel::saveOutputRequested; *reinterpret_cast<_t *>(_a[1]) == _q_method) {
                *result = 6;
                return;
            }
        }
        {
            using _t = void (FilePanel::*)();
            if (_t _q_method = &FilePanel::cancelRequested; *reinterpret_cast<_t *>(_a[1]) == _q_method) {
                *result = 7;
                return;
            }
        }
        {
            using _t = void (FilePanel::*)();
            if (_t _q_method = &FilePanel::rerunRequested; *reinterpret_cast<_t *>(_a[1]) == _q_method) {
                *result = 8;
                return;
            }
        }
        {
            using _t = void (FilePanel::*)(const QStringList & );
            if (_t _q_method = &FilePanel::filesDropped; *reinterpret_cast<_t *>(_a[1]) == _q_method) {
                *result = 9;
                return;
            }
        }
    }
}

const QMetaObject *FilePanel::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *FilePanel::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_CLASSFilePanelENDCLASS.stringdata0))
        return static_cast<void*>(this);
    return QWidget::qt_metacast(_clname);
}

int FilePanel::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QWidget::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 10)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 10;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 10)
            *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType();
        _id -= 10;
    }
    return _id;
}

// SIGNAL 0
void FilePanel::uploadRequested()
{
    QMetaObject::activate(this, &staticMetaObject, 0, nullptr);
}

// SIGNAL 1
void FilePanel::compressRequested()
{
    QMetaObject::activate(this, &staticMetaObject, 1, nullptr);
}

// SIGNAL 2
void FilePanel::decompressRequested()
{
    QMetaObject::activate(this, &staticMetaObject, 2, nullptr);
}

// SIGNAL 3
void FilePanel::batchCompressRequested()
{
    QMetaObject::activate(this, &staticMetaObject, 3, nullptr);
}

// SIGNAL 4
void FilePanel::batchDecompressRequested()
{
    QMetaObject::activate(this, &staticMetaObject, 4, nullptr);
}

// SIGNAL 5
void FilePanel::saveCompressedRequested()
{
    QMetaObject::activate(this, &staticMetaObject, 5, nullptr);
}

// SIGNAL 6
void FilePanel::saveOutputRequested()
{
    QMetaObject::activate(this, &staticMetaObject, 6, nullptr);
}

// SIGNAL 7
void FilePanel::cancelRequested()
{
    QMetaObject::activate(this, &staticMetaObject, 7, nullptr);
}

// SIGNAL 8
void FilePanel::rerunRequested()
{
    QMetaObject::activate(this, &staticMetaObject, 8, nullptr);
}

// SIGNAL 9
void FilePanel::filesDropped(const QStringList & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 9, _a);
}
QT_WARNING_POP
