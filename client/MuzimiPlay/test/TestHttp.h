#ifndef TESTHTTP_H
#define TESTHTTP_H

#include "../netclient/netclient.h"
void TestHelloRequest()
{
    static network::NetClient httpClient;
    httpClient.hello();
}

#endif // TESTHTTP_H
