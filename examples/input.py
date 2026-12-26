# Py2C lexical analysis test

x = 10
y = 2.5

result = x + y

if result >= 100:
    if result >= 250:
        if result >= 500:
            print(result)
        else:
            print(250)
    else:
        if result >= 150:
            print(150)
        else:
            print(100)
else:
    if result >= 25:
        if result >= 50:
            print(50)
        else:
            print(25)
    else:
        if result >= 10:
            print(result)
        else:
            if result >= 3:
                print(3)
            else:
                print(0)