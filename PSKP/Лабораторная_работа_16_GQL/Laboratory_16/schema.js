const gql = require('graphql');

const schema = gql.buildSchema(`
    type Query {
        getFaculties(faculty: String): [FacultyObject]
        getTeachers(teacher: String): [TeacherObject]
        getPulpits(pulpit: String): [PulpitObject]
        getSubjects(subject: String): [SubjectObject]
        
        getTeachersByFaculty(faculty: String!): [TeacherObject]
        getSubjectsByFaculty(faculty: String!): [SubjectObject]
    }
    
    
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
    
 
    
    type Mutation {
        setFaculty(new_faculty: FacultyInput!): FacultyOutput!
        setTeacher(new_teacher: TeacherInput!): TeacherOutput!
        setPulpit(new_pulpit: PulpitInput!): PulpitOutput!
        setSubject(new_subject: SubjectInput!): SubjectOutput!
        
        delFaculty(faculty: String!): Boolean!
        delTeacher(teacher: String!): Boolean!
        delPulpit(pulpit: String!): Boolean!
        delSubject(subject: String!): Boolean!
    }
    
    input FacultyInput{
        FACULTY: String!
        FACULTY_NAME: String!
    }
    
    type FacultyOutput {
        FACULTY: String!
        FACULTY_NAME: String!
        operation: String!
    }
    
    input TeacherInput{
        PULPIT: String!
        TEACHER: String!
        TEACHER_NAME: String!
    }
    
    type TeacherOutput {
        PULPIT: String!
        TEACHER: String!
        TEACHER_NAME: String!
        operation: String!
    }
    
    input PulpitInput{
        PULPIT: String!
        PULPIT_NAME: String!
        FACULTY: String!
    }
    
    type PulpitOutput {
        PULPIT: String!
        PULPIT_NAME: String!
        FACULTY: String!
        operation: String!
    }
    
    input SubjectInput{
        SUBJECT: String!
        SUBJECT_NAME: String!
        PULPIT: String!
    }
    
    type SubjectOutput {
        SUBJECT: String!
        SUBJECT_NAME: String!
        PULPIT: String!
        operation: String!
    }
`);


module.exports = schema;