const gql = require('graphql');

const schema = gql.buildSchema(`
    type FacultyObject {
        FACULTY: String!
        FACULTY_NAME: String!
    }
    
    type TeacherObject { 
        TEACHER: String!
        TEACHER_NAME: String!
        PULPIT: String!
    }
    
    type PulpitObject {
        PULPIT: String!
        PULPIT_NAME: String!
        FACULTY: String!
    }
    
    type SubjectObject {
        SUBJECT: String!
        SUBJECT_NAME: String!
        PULPIT: String!
    }
    
    type Query {
        getFaculties(faculty: String): [FacultyObject]
        getTeachers(teacher: String): [TeacherObject]
        getPulpits(pulpit: String): [PulpitObject]
        getSubjects(subject: String): [SubjectObject]
    }
`);


module.exports = schema;