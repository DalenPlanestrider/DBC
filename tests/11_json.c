#include "dbc/format/json.h"
#include "dbc/string.h"
#include "dbc/log.h"
#include "dbc/math.h"

void composite() {
    const char* json = "{ \"bool1\": false, \"bool2\": true, \"null\": null, \"int\": 3, \"float\": 0.125, \"string\": \"This is a string\" }";

    DBCOptJson oj = dbc_jsonParse(json, NULL);

    DBC_ASSERT(oj.valid, "Failed to parse json in composite");

    DBCOptNumberParse oparse = dbc_strToDouble(dbc_strviewFrom("0.125"));
    DBC_ASSERT(oparse.valid, "Failed to parse 0.125");

    DBCJsonValue* jtree = oj.value;
    DBCJsonValue* b1 = dbc_jobjectValue(jtree, "bool1");
    DBCJsonValue* b2 = dbc_jobjectValue(jtree, "bool2");
    DBCJsonValue* n = dbc_jobjectValue(jtree, "null");
    DBCJsonValue* i = dbc_jobjectValue(jtree, "int");
    DBCJsonValue* f = dbc_jobjectValue(jtree, "float");
    DBCJsonValue* s = dbc_jobjectValue(jtree, "string");

    DBC_ASSERT(b1 && b1->type == JSON_BOOL && b1->value.boolean == false, "b1 wrong");
    DBC_ASSERT(b2 && b2->type == JSON_BOOL && b2->value.boolean == true, "b2 wrong");
    DBC_ASSERT(n && n->type == JSON_NULL, "n wrong");
    DBC_ASSERT(i && i->type == JSON_INTEGER && i->value.integer == 3, "i wrong");
    DBC_ASSERT(f && f->type == JSON_FLOATING && f->value.floating == oparse.value.f64, "f wrong");
    DBC_ASSERT(s && s->type == JSON_STRING && dbc_strequal(s->value.string, "This is a string"), "s wrong");

    dbc_jsonDeinit(jtree);
}

void objnesting1() {
    const char* json = "{ \"object\": { \"value\": false } }";

    DBCOptJson oj = dbc_jsonParse(json, NULL);

    DBC_ASSERT(oj.valid, "Failed to parse json in object nesting 1");

    DBCJsonValue* jtree = oj.value;
    DBCJsonValue* obj = dbc_jobjectValue(jtree, "object");
    DBCJsonValue* val = dbc_jobjectValue(obj, "value");

    DBC_ASSERT(obj && obj->type == JSON_OBJECT && obj->value.object.count == 1, "Object wrong");
    DBC_ASSERT(val && val->type == JSON_BOOL && val->value.boolean == false, "Value wrong");

    dbc_jsonDeinit(jtree);
}

void objnesting2() {
    const char* json = "{ \"obj1\": { \"obj2\": { \"val\": 3 } } }";

    DBCOptJson oj = dbc_jsonParse(json, NULL);

    DBC_ASSERT(oj.valid, "Failed to parse json in object nesting 2");

    DBCJsonValue* jtree = oj.value;
    DBCJsonValue* obj1 = dbc_jobjectValue(jtree, "obj1");
    DBCJsonValue* obj2 = dbc_jobjectValue(obj1, "obj2");
    DBCJsonValue* v = dbc_jobjectValue(obj2, "val");

    DBC_ASSERT(obj1 && obj1->type == JSON_OBJECT && obj1->value.object.count == 1, "Object 1 wrong");
    DBC_ASSERT(obj2 && obj2->type == JSON_OBJECT && obj2->value.object.count == 1, "Object 1 wrong");
    DBC_ASSERT(v && v->type == JSON_INTEGER && v->value.integer == 3, "Value wrong");

    dbc_jsonDeinit(jtree);
}

void objnesting3() {
    const char* json = "{ \"object\": { \"value\": false }, \"trailing\": 17 }";

    DBCOptJson oj = dbc_jsonParse(json, NULL);

    DBC_ASSERT(oj.valid, "Failed to parse json in object nesting 3");

    DBCJsonValue* jtree = oj.value;
    DBCJsonValue* obj = dbc_jobjectValue(jtree, "object");
    DBCJsonValue* val = dbc_jobjectValue(obj, "value");
    DBCJsonValue* trail = dbc_jobjectValue(jtree, "trailing");

    DBC_ASSERT(obj && obj->type == JSON_OBJECT && obj->value.object.count == 1, "Object wrong");
    DBC_ASSERT(val && val->type == JSON_BOOL && val->value.boolean == false, "Value wrong");
    DBC_ASSERT(trail && trail->type == JSON_INTEGER && trail->value.integer == 17, "Trailing wrong");

    dbc_jsonDeinit(jtree);
}

void emptyobj() {
    const char* json = "{ \"object\": {} }";

    DBCOptJson oj = dbc_jsonParse(json, NULL);

    DBC_ASSERT(oj.valid, "Failed to parse json");

    DBCJsonValue* jtree = oj.value;
    DBCJsonValue* obj = dbc_jobjectValue(jtree, "object");

    DBC_ASSERT(obj && obj->type == JSON_OBJECT && obj->value.object.count == 0, "Object wrong");

    dbc_jsonDeinit(jtree);
}

void array1() {
    const char* json = "{ \"array\": [ 10, 20, 30 ] }";

    DBCOptJson oj = dbc_jsonParse(json, NULL);

    DBC_ASSERT(oj.valid, "Failed to parse json");

    DBCJsonValue* jtree = oj.value;
    DBCJsonValue* arr = dbc_jobjectValue(jtree, "array");
    DBCJsonValue* a0 = arr->value.array.array[0];
    DBCJsonValue* a1 = arr->value.array.array[1];
    DBCJsonValue* a2 = arr->value.array.array[2];

    DBC_ASSERT(arr && arr->type == JSON_ARRAY && arr->value.array.count == 3, "Array invalid");
    DBC_ASSERT(a0 && a0->type == JSON_INTEGER && a0->value.integer == 10, "A0 invalid");
    DBC_ASSERT(a1 && a1->type == JSON_INTEGER && a1->value.integer == 20, "A1 invalid");
    DBC_ASSERT(a2 && a2->type == JSON_INTEGER && a2->value.integer == 30, "A2 invalid");
    
    dbc_jsonDeinit(jtree);
}

void array2() {
    
    const char* json = "{ \"array\": [ 100, true, null, 0.125, NaN, Infinity ] }";

    DBCOptJson oj = dbc_jsonParse(json, NULL);

    DBC_ASSERT(oj.valid, "Failed to parse json");

    DBCJsonValue* jtree = oj.value;
    DBCJsonValue* arr = dbc_jobjectValue(jtree, "array");
    DBCJsonValue* a0 = arr->value.array.array[0];
    DBCJsonValue* a1 = arr->value.array.array[1];
    DBCJsonValue* a2 = arr->value.array.array[2];
    DBCJsonValue* a3 = arr->value.array.array[3];
    DBCJsonValue* a4 = arr->value.array.array[4];
    DBCJsonValue* a5 = arr->value.array.array[5];

    DBC_ASSERT(arr && arr->type == JSON_ARRAY && arr->value.array.count == 6, "Array invalid");
    DBC_ASSERT(a0 && a0->type == JSON_INTEGER && a0->value.integer == 100, "A0 invalid");
    DBC_ASSERT(a1 && a1->type == JSON_BOOL && a1->value.integer == true, "A1 invalid");
    DBC_ASSERT(a2 && a2->type == JSON_NULL, "A2 invalid");
    DBC_ASSERT(a3 && a3->type == JSON_FLOATING && a3->value.floating == 0.125, "A3 invalid");
    DBC_ASSERT(a4 && a4->type == JSON_FLOATING && dbc_isnan(a4->value.floating), "A4 invalid");
    DBC_ASSERT(a5 && a5->type == JSON_FLOATING && a5->value.floating == INFINITY, "A5 invalid");

    dbc_jsonDeinit(jtree);
}

void stress1() {
const char* json =
"{\n    \"key1\": [ {\"id\": 0, \"val\": 0}, {\"id\": 1, \"val\": 2}, {\"id\": 2, \"val\": 4} ],\n    \"schema\": null, \"child\": { \"name\": \"namehere\"}\n}";

    DBCOptJson oj = dbc_jsonParse(json, NULL);
    DBC_ASSERT(oj.valid, "Failed to parse json");

    DBCJsonValue* jtree = oj.value;
    DBCJsonValue* arr = dbc_jobjectValue(jtree, "key1");
    DBCJsonValue* schema = dbc_jobjectValue(jtree, "schema");
    DBCJsonValue* child = dbc_jobjectValue(jtree, "child");

    DBC_ASSERT(arr && arr->type == JSON_ARRAY && arr->value.array.count == 3, "Array wrong");
    DBC_ASSERT(schema && schema->type == JSON_NULL, "Schema wrong");
    DBC_ASSERT(child && child->type == JSON_OBJECT && child->value.object.count == 1, "Object wrong");

    for(int64_t i = 0; i < (int64_t)arr->value.array.count; i++) {
        DBCJsonValue* arritem = arr->value.array.array[i];
        DBCJsonValue* id = dbc_jobjectValue(arritem, "id");
        DBCJsonValue* val = dbc_jobjectValue(arritem, "val");

        DBC_ASSERT(arritem && arritem->type == JSON_OBJECT && arritem->value.object.count == 2, "Array object wrong");
        DBC_ASSERT(id && id->type == JSON_INTEGER && id->value.integer == i, "Array object id wrong");
        DBC_ASSERT(val && val->type == JSON_INTEGER && val->value.integer == i * 2, "Array object value wrong");
    }

    DBCJsonValue* childname = dbc_jobjectValue(child, "name");

    DBC_ASSERT(childname && childname->type == JSON_STRING && dbc_strequal(childname->value.string, "namehere"), "Child name wrong");

    dbc_jsonDeinit(jtree);
}

int main() {
    composite();
    objnesting1();
    objnesting2();
    objnesting3();
    array1();
    array2();
    stress1();

    return 0;
} 