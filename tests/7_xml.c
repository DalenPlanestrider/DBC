#include "dbc/format/xml.h"
#include "dbc/os.h"
#include "dbc/file.h"
#include "dbc/log.h"


int data1() {
    DBCOptFile file;
    defer(file = dbc_fileOpen("7_data1.xml", "r", NULL), dbc_fileClose(&file)) {

        if (file.code) {
            DBC_ERROR("Failed to open file: {code}", file.code);
            return 1;
        }

        DBCOptXML xml;
        defer(xml = dbc_xmlParseStream(&file, NULL), dbc_xmlDeinit(&xml)) {
            if (xml.code) {
                DBC_ERROR("Failed to parse XML: {code}", xml.code);
                return 2;
            }
            
            DBCXMLNode* root = &xml.root;

            if (!root->name) { return 3;}
            if (!dbc_strequalStrToC(root->name, "root")) { return 4; }
            if (root->text) { return 5; }
            if (root->tail) { return 6; }
            if (root->childCount != 1) { return 7; }
            if (root->attribCount > 0) { return 8; }

            DBCXMLNode* child = &root->children[0];

            if (!child->name) { return 9; }
            if (!dbc_strequalStrToC(child->name, "child")) { return 10; }
            if (!child->text) { return 11; }
            if (!dbc_strequalStrToC(child->text, "Child text")) { return 12; }
            if (child->tail) { return 13; }
            if (child->childCount > 0) { return 14; }
            if (child->attribCount > 0) { return 15; }
        }
    }

    return 0;
}

int data2() {
    DBCOptFile file;
    defer(file = dbc_fileOpen("7_data2.xml", "r", NULL), dbc_fileClose(&file)) {

        if (file.code) {
            DBC_ERROR("Failed to open file: {code}", file.code);
            return 16;
        }

        DBCOptXML xml;
        defer(xml = dbc_xmlParseStream(&file, NULL), dbc_xmlDeinit(&xml)) {
            if (xml.code) {
                DBC_ERROR("Failed to parse XML: {code}", xml.code);
                return 17;
            }
            
            DBCXMLNode* root = &xml.root;

            if (!root->name) { return 18;}
            if (!dbc_strequalStrToC(root->name, "root")) { return 19; }
            if (root->text) { return 20; }
            if (root->tail) { return 21; }
            if (root->childCount != 2) { return 22; }
            if (root->attribCount > 0) { return 23; }

            DBCXMLNode* child = &root->children[0];

            if (!child->name) { return 24; }
            if (!dbc_strequalStrToC(child->name, "child")) { return 25; }
            if (!child->text) { return 26; }
            if (!dbc_strequalStrToC(child->text, "Some")) { return 27; }
            if (child->tail) { return 28; }
            if (child->childCount > 0) { return 29; }
            if (child->attribCount > 0) { return 30; }

            child = &root->children[1];

            if (!child->name) { return 31; }
            if (!dbc_strequalStrToC(child->name, "child")) { return 32; }
            if (!child->text) { return 33; }
            if (!dbc_strequalStrToC(child->text, "Text")) { return 34; }
            if (child->tail) { return 35; }
            if (child->childCount > 0) { return 36; }
            if (child->attribCount > 0) { return 37; }
        }
    }

    return 0;

}

int data3() {
    DBCOptFile file;
    defer(file = dbc_fileOpen("7_data3.xml", "r", NULL), dbc_fileClose(&file)) {

        if (file.code) {
            DBC_ERROR("Failed to open file: {code}", file.code);
            return 38;
        }

        DBCOptXML xml;
        defer(xml = dbc_xmlParseStream(&file, NULL), dbc_xmlDeinit(&xml)) {
            if (xml.code) {
                DBC_ERROR("Failed to parse XML: {code}", xml.code);
                return 39;
            }
            
            DBCXMLNode* root = &xml.root;

            if (!root->name) { 
                DBC_ERROR("Data3: root has no name");
                return 40;
            }

            if (!dbc_strequalStrToC(root->name, "root")) {
                DBC_ERROR("Data3: expected root's name as root, got {str*}", root->name);
                return 41;
            }

            if (root->text) {
                DBC_ERROR("Data3: root has text");
                return 42;
            }

            if (root->tail) {
                DBC_ERROR("Data3: root has tail");
                return 43;
            }

            if (root->childCount != 0) {
                DBC_ERROR("Data3: root has children");
                return 44;
            }

            if (root->attribCount != 1) {
                DBC_ERROR("Data3: root doesn't have exactly one attribute");
                return 45;
            }

            for(size_t i = 0; i < root->attribCap; i++) {
                if (root->attribKeys[i]) {
                    if (!dbc_strequalStrToC(root->attribKeys[i], "attrib")) {
                        DBC_ERROR("Data3: expected root to attribute attrib, got {str*}", root->attribKeys[i]);
                        return 46;
                    }

                    if (!dbc_strequalStrToC(root->attribValues[i], "value")) {
                        DBC_ERROR("Data3: expected root[\"attrib\"] to be value, got {str*}", root->attribValues[i]);
                        return 47;
                    }
                    break;
                }
            }
        }
    }

    return 0;
}

int data4() {
    DBCOptFile file;
    DBCXMLCTX ctx = {
        .errFilePath = "/home/dalen/git/personal/dbc/tests/7_data4.xml"
    };

    defer(file = dbc_fileOpen("7_data4.xml", "r", NULL), dbc_fileClose(&file)) {

        if (file.code) {
            DBC_ERROR("Failed to open file: {code}", file.code);
            return 48;
        }

        DBCOptXML xml;
        defer(xml = dbc_xmlParseStream(&file, &ctx), dbc_xmlDeinit(&xml)) {
            if (xml.code) {
                DBC_ERROR("Failed to parse XML: {code}", xml.code);
                return 49;
            }

            // 36 PLANT

            DBCXMLNode* root = &xml.root;

            if (!root->name || !dbc_strequalStrToC(root->name, "CATALOG")) {
                DBC_ERROR("Data4: expected root's name as CATALOG, got {str*}", root->name);
                return 50;
            }

            if (root->childCount != 36) {
                DBC_ERROR("Data4: expected to have 36 children, had {size_t}", root->childCount);
                return 51;
            }
        }
    }
 
    return 0;
}

int main() {
    int code;

    if ((code = data1())) { return code; }
    if ((code = data2())) { return code; }
    if ((code = data3())) { return code; }
    if ((code = data4())) { return code; }

    return 0;
}