#include <gtest/gtest.h>
#include "object.hpp"

/*
    how to run a unit test
    TEST(name of the class, name of the test)
    {
        and then your test, which is basically for comparing the value of the output 
        to the expected value from the function called with the function calls EXPECT_*...
    }

*/

TEST(GitBlob, RoundTrip)
{
    GitBlob blob;
    blob.deserialize("hello");

    EXPECT_EQ(blob.serialize(), "hello");
    EXPECT_EQ(blob.fmt(), "blob");
}


namespace                                   
{
    GitBlob make_blob(const std::string& content)  
    {
        GitBlob blob;                      
        blob.deserialize(content);         
        return blob;                       
    }
}

TEST(ObjectHash, EmptyBlob)                 // TEST(group, name): one independent test
{
    EXPECT_EQ(object_hash(make_blob("")).second, "e69de29bb2d1d6434b8b29ae775ad8c2e48c5391");
}

TEST(ObjectHash, Hello)
{
    EXPECT_EQ(object_hash(make_blob("hello")).second, "b6fc4c620b67d95f953a5c1c1230aaab5db5a1b0");
}

TEST(ObjectHash, HelloNewline)
{
    EXPECT_EQ(object_hash(make_blob("hello\n")).second, "ce013625030ba8dba906f756967f9e9ca394464a");
}

TEST(ObjectHash, RawHasHeaderThenContent)
{
    EXPECT_EQ(object_hash(make_blob("hello")).first, std::string("blob 5\0hello", 12));
}


