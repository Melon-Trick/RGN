"""JNI record emission over compiler-discovered fields and explicit conversion policies."""
import re


def enum_name(name):
    return re.sub(r"(?<!^)(?=[A-Z])", "_", name).upper()


def copy_record(name, target, fields, descriptor, expression):
    output = ['static jobject copy(JNIEnv& env,const ' + name + '& value){LocalFrame frame(env,64);checked(env,frame.valid());\n']
    arguments = []
    for index, (field, field_type) in enumerate(fields):
        local = 'field' + str(index)
        output.append('auto ' + local + '=' + expression(field, field_type) + ';\n')
        arguments.append(local)
    signature = '(' + ''.join(descriptor(field_type) for _, field_type in fields) + ')V'
    output.append('return frame.pop(construct(env,"' + target + '","' + signature + '",'
                  + ','.join(arguments) + '));}\n')
    return ''.join(output)


def read_record(name, target, fields, expression):
    return ('static ' + name + ' read(JNIEnv& env,jobject value){LocalFrame frame(env,64);checked(env,frame.valid());'
            'auto type=checked(env,env.FindClass("' + target + '"));requireInstance(env,value,type);Record input(env,value);\nreturn {'
            + ','.join(expression(field, field_type) for field, field_type in fields) + '};}\n')
